#define _USE_MATH_DEFINES

#include <opencv2/opencv.hpp>
#include <cmath>
#include <cstdlib>

using namespace cv;
using namespace std;

void Hand_Tracking();
int BFS(Mat flow, int height, int width, int* motion, int& x_min, int& x_max, int& y_min, int& y_max, Mat& motionMask);
void Fill_MotionMask(Mat motionMask);

void Gradient(Mat input, int height, int width, int* ix, int* iy);
void Magnitude(int height, int width, float* val, int* ix, int* iy);
void Orientation(int height, int width, int* ix, int* iy, float* dir);
void Hand_Gradient(Mat input, Mat motionMask, Point& best_tip, Point& best_base, bool& fingerFound);

void Edge_Pair(Mat input, int height, int width, float* val, float* dir, Mat motionMask, Point& best_tip, Point& best_base, bool& fingerFound);
void BFS_Midpoint(Mat input, int height, int width, int* midpoint, float* midpoint_dir, Mat motionMask, float* val, float* dir, Point& best_tip, Point& best_base, bool& fingerFound);

float Tip_Gradient(int height, int width, float* val, float* dir, Point p, Point other);
void Pointing_Direction(Mat img, Mat EdgeImage, Rect handROI, Point tip, Point base);

void Object_Gradient(Mat input, Mat& EdgeImage);
bool Object_BFS(Mat img, Mat EdgeImage, Rect handROI, Point hit);

int main()
{
    Hand_Tracking();

    return 0;
}

void Hand_Tracking() {
    VideoCapture capture(0);

    Mat frame, img, gray, prevFrame;
    Mat flow;
    Mat motionMask, lastMotionMask;
    Mat EdgeImage;

    int x, y;
    int height, width, grid_height, grid_width;
    int x_min, x_max;
    int y_min, y_max;
    int nx, ny;
    int count;
    int key;

    float u, v, mag;
    float threshold = 2.0f;
    int margin = 15;

    int* motion = nullptr;

    Rect handROI, currentROI;
    Point best_tip, best_base;
    Point tip, base;

    bool handFound = false;
    bool fingerFound = false;
    bool partialMotion;
    bool tipInside, baseInside;

    while (true) {
        capture >> frame;

        if (frame.empty()) break;

        height = frame.rows;
        width = frame.cols;
        img = frame.clone();
        cvtColor(frame, gray, COLOR_BGR2GRAY);

        // Object Gradient
        Object_Gradient(gray, EdgeImage);

        if (!prevFrame.empty()) {
            // Optical Flow
            calcOpticalFlowFarneback(prevFrame, gray, flow, 0.4, 1, 12, 2, 8, 1.2, 0);

            grid_height = (height + 4) / 5;
            grid_width = (width + 4) / 5;

            motion = (int*)calloc(grid_height * grid_width, sizeof(int));

            // Flow Magnitude
            for (y = 0; y < height; y += 5) {
                for (x = 0; x < width; x += 5) {
                    Point2f flowatxy = flow.at<Point2f>(y, x);
                    u = flowatxy.x;
                    v = flowatxy.y;
                    mag = sqrt(u * u + v * v);

                    if (mag > threshold) {
                        nx = cvRound(x + u);
                        ny = cvRound(y + v);

                        if (nx < 0 || nx >= width || ny < 0 || ny >= height) continue;

                        // Save Valid Flow
                        motion[(y / 5) * grid_width + (x / 5)] = 1;

                        // Draw Optical Flow
                        line(img, Point(x, y), Point(nx, ny), Scalar(0, 255, 0), 1);
                    }
                }
            }

            // BFS
            motionMask = Mat(height, width, CV_8UC1, Scalar(0));
            count = BFS(flow, height, width, motion, x_min, x_max, y_min, y_max, motionMask);

            free(motion);

            // Dynamic ROI Update
            if (count >= 50) {
                x_min -= margin;
                x_max += margin;
                y_min -= margin;
                y_max += margin;

                // Boundary Check
                if (x_min < 0) x_min = 0;
                if (y_min < 0) y_min = 0;
                if (x_max >= width) x_max = width - 1;
                if (y_max >= height) y_max = height - 1;

                currentROI = Rect(x_min, y_min, x_max - x_min + 1, y_max - y_min + 1);

                // Partial Motion Check
                partialMotion = false;

                if (handFound && fingerFound) {
                    // Check Current ROI Inside Previous ROI
                    if (currentROI.x >= handROI.x && currentROI.y >= handROI.y &&
                        currentROI.x + currentROI.width <= handROI.x + handROI.width &&
                        currentROI.y + currentROI.height <= handROI.y + handROI.height) {

                        // Check Previous Tip & Base
                        tipInside = tip.x >= currentROI.x && tip.x < currentROI.x + currentROI.width &&
                            tip.y >= currentROI.y && tip.y < currentROI.y + currentROI.height;

                        baseInside = base.x >= currentROI.x && base.x < currentROI.x + currentROI.width &&
                            base.y >= currentROI.y && base.y < currentROI.y + currentROI.height;

                        if (!tipInside || !baseInside) partialMotion = true;
                    }
                }

                // Update Hand ROI & Motion Mask
                if (!partialMotion) {
                    handROI = currentROI;
                    handFound = true;

                    // Save Last Motion Mask
                    motionMask.copyTo(lastMotionMask);

                    // Display Original Motion Mask
                    imshow("Hand Motion Mask Before", motionMask(handROI));

                    // Fill Motion Mask
                    Fill_MotionMask(lastMotionMask(handROI));
                }
            }

            // Display Hand ROI
            if (handFound) {
                imshow("Hand ROI", gray(handROI));
                imshow("Hand Motion Mask", lastMotionMask(handROI));

                // Finger Detection
                Hand_Gradient(gray(handROI), lastMotionMask(handROI), best_tip, best_base, fingerFound);

                rectangle(img, handROI, Scalar(255, 0, 0), 2, 8, 0);

                // Pointing Direction
                if (fingerFound) {
                    // Coordinate Transformation
                    tip.x = best_tip.x + handROI.x;
                    tip.y = best_tip.y + handROI.y;
                    base.x = best_base.x + handROI.x;
                    base.y = best_base.y + handROI.y;

                    Pointing_Direction(img, EdgeImage, handROI, tip, base);
                }
            }
        }

        gray.copyTo(prevFrame);
        imshow("Hand Tracking", img);

        key = waitKey(30);

        // Reset ROI
        if (key == 'r') {
            handFound = false;
            fingerFound = false;
            handROI = Rect();

            if (getWindowProperty("Hand ROI", WND_PROP_VISIBLE) >= 1) destroyWindow("Hand ROI");
        }

        if (key == 27) break;
    }

    capture.release();
}

int BFS(Mat flow, int height, int width, int* motion, int& x_min, int& x_max, int& y_min, int& y_max, Mat& motionMask) {
    int grid_height = (height + 4) / 5;
    int grid_width = (width + 4) / 5;
    int V = grid_height * grid_width;

    int* check = (int*)calloc(V, sizeof(int));
    int* queue = (int*)calloc(V, sizeof(int));

    int front, rear;
    int i, j, v;
    int x, y, xx, yy;
    int nx, ny;
    int min_x, max_x;
    int min_y, max_y;

    int max_count = 0;
    int component = 0;
    int max_component = 0;
    int range = 5;

    // Connected Components
    for (i = 0; i < V; i++) {
        if (motion[i] == 0 || check[i] != 0) continue;

        component++;

        // Initialize Queue
        front = 0; rear = 0;
        max_x = 0; min_x = width;
        max_y = 0; min_y = height;

        // put(i)
        queue[rear++] = i;
        check[i] = component;

        // BFS
        while (front < rear) {
            // get()
            v = queue[front++];
            x = v % grid_width;
            y = v / grid_width;

            // Current Position
            Point2f flowatxy = flow.at<Point2f>(y * 5, x * 5);
            nx = cvRound(x * 5 + flowatxy.x);
            ny = cvRound(y * 5 + flowatxy.y);

            // Visit
            if (nx < min_x) min_x = nx;
            if (nx > max_x) max_x = nx;
            if (ny < min_y) min_y = ny;
            if (ny > max_y) max_y = ny;

            // Search 8-neighbor
            for (yy = y - 1; yy <= y + 1; yy++) {
                for (xx = x - 1; xx <= x + 1; xx++) {
                    if (xx < 0 || xx >= grid_width || yy < 0 || yy >= grid_height) continue;

                    j = yy * grid_width + xx;

                    if (motion[j] == 1 && check[j] == 0) {
                        // put(j)
                        queue[rear++] = j;
                        check[j] = component;
                    }
                }
            }
        }

        // Select Largest Component
        if (rear > max_count) {
            max_count = rear;
            max_component = component;

            x_min = min_x;
            x_max = max_x;
            y_min = min_y;
            y_max = max_y;
        }
    }

    // Generate Motion Mask
    if (max_component != 0) {
        for (i = 0; i < V; i++) {
            if (check[i] != max_component) continue;

            x = i % grid_width;
            y = i / grid_width;

            Point2f flowatxy = flow.at<Point2f>(y * 5, x * 5);
            nx = cvRound(x * 5 + flowatxy.x);
            ny = cvRound(y * 5 + flowatxy.y);

            // Motion Region
            for (yy = ny - range; yy <= ny + range; yy++) {
                for (xx = nx - range; xx <= nx + range; xx++) {
                    if (xx < 0 || xx >= width || yy < 0 || yy >= height) continue;

                    motionMask.at<uchar>(yy, xx) = 255;
                }
            }
        }
    }

    free(check);
    free(queue);

    return max_count;
}

void Fill_MotionMask(Mat motionMask) {
    int height = motionMask.rows;
    int width = motionMask.cols;
    int V = height * width;

    int* check = (int*)calloc(V, sizeof(int));
    int* queue = (int*)calloc(V, sizeof(int));

    int front = 0, rear = 0;
    int i, j, v, k;
    int x, y, xx, yy;

    int dx[4] = { -1, 1, 0, 0 };
    int dy[4] = { 0, 0, -1, 1 };

    // Boundary Pixels
    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            if (x != 0 && x != width - 1 && y != 0 && y != height - 1) continue;

            i = y * width + x;

            if (motionMask.at<uchar>(y, x) == 0) {
                // put(i)
                queue[rear++] = i;
                check[i] = 1;
            }
        }
    }

    // BFS
    while (front < rear) {
        // get()
        v = queue[front++];
        x = v % width;
        y = v / width;

        // Search 4-neighbor
        for (k = 0; k < 4; k++) {
            xx = x + dx[k];
            yy = y + dy[k];

            if (xx < 0 || xx >= width || yy < 0 || yy >= height) continue;

            j = yy * width + xx;

            if (motionMask.at<uchar>(yy, xx) == 0 && check[j] == 0) {
                // put(j)
                queue[rear++] = j;
                check[j] = 1;
            }
        }
    }

    // Fill Internal Region
    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            i = y * width + x;

            if (motionMask.at<uchar>(y, x) == 0 && check[i] == 0) {
                motionMask.at<uchar>(y, x) = 255;
            }
        }
    }

    free(check);
    free(queue);
}

void Gradient(Mat input, int height, int width, int* ix, int* iy) {
    int x, y, xx, yy;
    int conv_x, conv_y;

    const int m_size = 9;
    int m_index, m_width = 3;

    int mask_x[m_size] = {
        -1, 0, 1,
        -1, 0, 1,
        -1, 0, 1
    };

    int mask_y[m_size] = {
        -1, -1, -1,
         0,  0,  0,
         1,  1,  1
    };

    // Convolution
    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            conv_x = 0; conv_y = 0;

            for (yy = y - m_width / 2; yy <= y + m_width / 2; yy++) {
                for (xx = x - m_width / 2; xx <= x + m_width / 2; xx++) {
                    if (yy < 0 || yy >= height || xx < 0 || xx >= width) continue;

                    m_index = (yy - y + m_width / 2) * m_width + (xx - x + m_width / 2);

                    conv_x += input.at<uchar>(yy, xx) * mask_x[m_index];
                    conv_y += input.at<uchar>(yy, xx) * mask_y[m_index];
                }
            }

            ix[y * width + x] = conv_x;
            iy[y * width + x] = conv_y;
        }
    }
}

void Magnitude(int height, int width, float* val, int* ix, int* iy) {
    int x, y;
    int conv_x, conv_y;
    float mag;

    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            conv_x = ix[y * width + x];
            conv_y = iy[y * width + x];

            mag = sqrt(float(conv_x * conv_x + conv_y * conv_y));
            val[y * width + x] = mag;
        }
    }
}

void Orientation(int height, int width, int* ix, int* iy, float* dir) {
    int x, y;
    int conv_x, conv_y;
    float angle;

    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            conv_x = ix[y * width + x];
            conv_y = iy[y * width + x];

            angle = (float)atan2(conv_y, conv_x);
            angle = (float)(angle * 180.0 / M_PI);

            if (angle < 0) angle += 360.0f;

            dir[y * width + x] = angle;
        }
    }
}

void Hand_Gradient(Mat input, Mat motionMask, Point& best_tip, Point& best_base, bool& fingerFound) {
    int height = input.rows;
    int width = input.cols;
    int x, y;

    float max = 0.0f;
    float angle;
    float edge_threshold = 40.0f;

    int* ix;
    int* iy;
    float* val;
    float* dir;

    ix = (int*)calloc(height * width, sizeof(int));
    iy = (int*)calloc(height * width, sizeof(int));
    val = (float*)calloc(height * width, sizeof(float));
    dir = (float*)calloc(height * width, sizeof(float));

    Mat MagImage(height, width, CV_8UC1);
    Mat DirImage(height, width, CV_8UC3);

    // Gradient
    Gradient(input, height, width, ix, iy);

    // Magnitude
    Magnitude(height, width, val, ix, iy);

    // Orientation
    Orientation(height, width, ix, iy, dir);

    // Find Maximum Magnitude
    for (y = 1; y < height - 1; y++) {
        for (x = 1; x < width - 1; x++) {
            if (val[y * width + x] > max) max = val[y * width + x];
        }
    }

    // Normalization
    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            if (y == 0 || y == height - 1 || x == 0 || x == width - 1 || max == 0) {
                MagImage.at<uchar>(y, x) = 0;
            }
            else {
                MagImage.at<uchar>(y, x) = (uchar)(val[y * width + x] / max * 255.0f);
            }
        }
    }

    imshow("Hand Magnitude", MagImage);

    // Display Orientation
    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            angle = dir[y * width + x];

            if (y == 0 || y == height - 1 || x == 0 || x == width - 1 || val[y * width + x] < edge_threshold) {
                DirImage.at<Vec3b>(y, x) = Vec3b(0, 0, 0);
            }
            else if (angle < 45 || angle >= 315) {
                DirImage.at<Vec3b>(y, x) = Vec3b(0, 0, 255);
            }
            else if (angle < 135) {
                DirImage.at<Vec3b>(y, x) = Vec3b(0, 255, 0);
            }
            else if (angle < 225) {
                DirImage.at<Vec3b>(y, x) = Vec3b(255, 0, 0);
            }
            else {
                DirImage.at<Vec3b>(y, x) = Vec3b(0, 255, 255);
            }
        }
    }

    imshow("Hand Orientation", DirImage);

    // Edge Pair
    Edge_Pair(input, height, width, val, dir, motionMask, best_tip, best_base, fingerFound);

    free(ix);
    free(iy);
    free(val);
    free(dir);
}

void Edge_Pair(Mat input, int height, int width, float* val, float* dir, Mat motionMask, Point& best_tip, Point& best_base, bool& fingerFound) {
    int x, y, xx, yy;
    int cx, cy;
    int d, s;
    int x1, y1, x2, y2;

    int min_dist = 8;
    int max_dist = 30;

    float angle, rad;
    float dx, dy;
    float diff;

    float angle2, rad2;
    float dx2, dy2;

    float pair_dir;
    float strength;

    float edge_threshold = 40.0f;
    float angle_threshold = 25.0f;

    int* midpoint = (int*)calloc(height * width, sizeof(int));
    float* midpoint_dir = (float*)calloc(height * width, sizeof(float));
    float* midpoint_strength = (float*)calloc(height * width, sizeof(float));

    Mat PairImage;
    cvtColor(input, PairImage, COLOR_GRAY2BGR);

    // Edge Pair Matching
    for (y = 1; y < height - 1; y++) {
        for (x = 1; x < width - 1; x++) {
            // Check First Edge
            if (val[y * width + x] < edge_threshold) continue;

            angle = dir[y * width + x];
            rad = (float)(angle * M_PI / 180.0);
            dx = cos(rad);
            dy = sin(rad);

            // First Edge Local Maximum
            x1 = cvRound(x + dx);
            y1 = cvRound(y + dy);
            x2 = cvRound(x - dx);
            y2 = cvRound(y - dy);

            if (val[y * width + x] < val[y1 * width + x1] || val[y * width + x] < val[y2 * width + x2]) continue;

            // Search Both Directions
            for (s = -1; s <= 1; s += 2) {
                for (d = min_dist; d <= max_dist; d++) {
                    xx = cvRound(x + s * d * dx);
                    yy = cvRound(y + s * d * dy);

                    // Boundary Check
                    if (xx <= 0 || xx >= width - 1 || yy <= 0 || yy >= height - 1) break;

                    // Check Second Edge
                    if (val[yy * width + xx] < edge_threshold) continue;

                    // Orientation Difference
                    diff = fabs(angle - dir[yy * width + xx]);
                    if (diff > 180.0f) diff = 360.0f - diff;

                    // Check Opposite Direction
                    if (fabs(diff - 180.0f) > angle_threshold) continue;

                    // Second Edge Direction
                    angle2 = dir[yy * width + xx];
                    rad2 = (float)(angle2 * M_PI / 180.0);
                    dx2 = cos(rad2);
                    dy2 = sin(rad2);

                    // Second Edge Local Maximum
                    x1 = cvRound(xx + dx2);
                    y1 = cvRound(yy + dy2);
                    x2 = cvRound(xx - dx2);
                    y2 = cvRound(yy - dy2);

                    if (val[yy * width + xx] < val[y1 * width + x1] || val[yy * width + xx] < val[y2 * width + x2]) continue;

                    // Calculate Midpoint
                    cx = (x + xx) / 2;
                    cy = (y + yy) / 2;

                    // Midpoint Orientation
                    pair_dir = angle;
                    if (pair_dir >= 180.0f) pair_dir -= 180.0f;

                    // Edge Pair Strength
                    strength = val[y * width + x];
                    if (val[yy * width + xx] < strength) {
                        strength = val[yy * width + xx];
                    }

                    // Save Midpoint & Orientation
                    if (midpoint[cy * width + cx] == 0 || strength > midpoint_strength[cy * width + cx]) {
                        midpoint[cy * width + cx] = 1;
                        midpoint_dir[cy * width + cx] = pair_dir;
                        midpoint_strength[cy * width + cx] = strength;
                    }

                    // Display Midpoint
                    PairImage.at<Vec3b>(cy, cx) = Vec3b(0, 255, 0);

                    break;
                }
            }
        }
    }

    imshow("Hand Edge Pair", PairImage);

    // BFS Midpoint
    BFS_Midpoint(input, height, width, midpoint, midpoint_dir, motionMask, val, dir, best_tip, best_base, fingerFound);

    free(midpoint);
    free(midpoint_dir);
    free(midpoint_strength);
}

void BFS_Midpoint(Mat input, int height, int width, int* midpoint, float* midpoint_dir, Mat motionMask, float* val, float* dir, Point& best_tip, Point& best_base, bool& fingerFound) {
    int V = height * width;

    int* check = (int*)calloc(V, sizeof(int));
    int* queue = (int*)calloc(V, sizeof(int));

    int front, rear;
    int i, j, v, k;
    int x, y, xx, yy;

    int range = 3;
    int min_count = 15;

    float angle;
    float diff;
    float angle_threshold = 30.0f;

    int x1, y1, x2, y2;
    int dx, dy;
    int dist, max_dist;
    int p1, p2;

    float length;
    float error, error_sum, mean_error;
    float min_length = 35.0f;
    float max_error = 4.0f;

    int motion_count;
    float overlap;
    float min_overlap = 0.5f;
    float max_overlap = 0.0f;
    float best_length = 0.0f;

    float response1, response2;
    float max_response;
    float min_response = 40.0f;
    float min_response_diff = 0.15f;

    Point best_p1, best_p2;
    bool axisFound = false;

    Mat GroupImage;
    cvtColor(input, GroupImage, COLOR_GRAY2BGR);

    fingerFound = false;

    // Connected Components
    for (i = 0; i < V; i++) {
        if (midpoint[i] == 0 || check[i] == 1) continue;

        // Initialize Queue
        front = 0; rear = 0;

        // put(i)
        queue[rear++] = i;
        check[i] = 1;

        // BFS
        while (front < rear) {
            // get()
            v = queue[front++];
            x = v % width;
            y = v / width;

            angle = midpoint_dir[v];

            // Search Neighbor
            for (yy = y - range; yy <= y + range; yy++) {
                for (xx = x - range; xx <= x + range; xx++) {
                    if (xx < 0 || xx >= width || yy < 0 || yy >= height) continue;

                    j = yy * width + xx;

                    if (midpoint[j] == 0 || check[j] == 1) continue;

                    // Orientation Difference
                    diff = fabs(angle - midpoint_dir[j]);
                    if (diff > 90.0f) diff = 180.0f - diff;

                    // Check Similar Orientation
                    if (diff > angle_threshold) continue;

                    // put(j)
                    queue[rear++] = j;
                    check[j] = 1;
                }
            }
        }

        // Select Valid Component
        if (rear < min_count) continue;

        // Find Farthest Points
        max_dist = 0;
        p1 = queue[0];
        p2 = queue[0];

        for (j = 0; j < rear - 1; j++) {
            x1 = queue[j] % width;
            y1 = queue[j] / width;

            for (k = j + 1; k < rear; k++) {
                x2 = queue[k] % width;
                y2 = queue[k] / width;

                dx = x2 - x1;
                dy = y2 - y1;
                dist = dx * dx + dy * dy;

                if (dist > max_dist) {
                    max_dist = dist;
                    p1 = queue[j];
                    p2 = queue[k];
                }
            }
        }

        // Length
        length = sqrt((float)max_dist);
        if (length < min_length) continue;

        // Linearity
        x1 = p1 % width;
        y1 = p1 / width;
        x2 = p2 % width;
        y2 = p2 / width;

        dx = x2 - x1;
        dy = y2 - y1;

        error_sum = 0.0f;

        for (j = 0; j < rear; j++) {
            x = queue[j] % width;
            y = queue[j] / width;

            error = fabs((float)(dx * (y - y1) - dy * (x - x1))) / length;
            error_sum += error;
        }

        mean_error = error_sum / rear;
        if (mean_error > max_error) continue;

        // Motion Overlap
        motion_count = 0;

        for (j = 0; j < rear; j++) {
            x = queue[j] % width;
            y = queue[j] / width;

            if (motionMask.at<uchar>(y, x) == 255) motion_count++;
        }

        overlap = (float)motion_count / rear;
        if (overlap < min_overlap) continue;

        // Select Best Finger Axis
        if (overlap > max_overlap || (overlap == max_overlap && length > best_length)) {
            max_overlap = overlap;
            best_length = length;

            best_p1 = Point(x1, y1);
            best_p2 = Point(x2, y2);

            axisFound = true;
        }
    }

    // Tip & Base Detection
    if (axisFound) {
        // Tip Gradient
        response1 = Tip_Gradient(height, width, val, dir, best_p1, best_p2);
        response2 = Tip_Gradient(height, width, val, dir, best_p2, best_p1);

        if (response1 > response2) max_response = response1;
        else max_response = response2;

        // Display Center Axis
        line(GroupImage, best_p1, best_p2, Scalar(0, 255, 0), 2);

        // Check Gradient Response
        if (max_response >= min_response && fabs(response1 - response2) >= max_response * min_response_diff) {
            // Determine Tip & Base
            if (response1 > response2) {
                best_tip = best_p1;
                best_base = best_p2;
            }
            else {
                best_tip = best_p2;
                best_base = best_p1;
            }

            fingerFound = true;

            // Display Tip & Base
            circle(GroupImage, best_tip, 4, Scalar(0, 0, 255), -1);
            circle(GroupImage, best_base, 4, Scalar(255, 0, 0), -1);
        }
        else {
            // Display Undetermined Endpoints
            circle(GroupImage, best_p1, 4, Scalar(0, 255, 255), -1);
            circle(GroupImage, best_p2, 4, Scalar(0, 255, 255), -1);
        }
    }

    imshow("Hand Midpoint BFS", GroupImage);

    free(check);
    free(queue);
}

float Tip_Gradient(int height, int width, float* val, float* dir, Point p, Point other) {
    int x, y, t, s;
    int forward, backward, range;

    float dx, dy;
    float nx, ny;
    float length;

    float rad;
    float gx, gy;

    float response, max_response;
    float response_sum = 0.0f;

    float edge_threshold = 40.0f;
    float angle_threshold = 0.866f;

    // Direction Vector
    dx = (float)(p.x - other.x);
    dy = (float)(p.y - other.y);
    length = sqrt(dx * dx + dy * dy);

    if (length == 0.0f) return 0.0f;

    dx /= length;
    dy /= length;

    // Normal Vector
    nx = -dy;
    ny = dx;

    // Search Range
    forward = (int)(length * 0.4f);
    backward = (int)(length * 0.1f);
    range = (int)(length * 0.1f);

    // Search Tip Gradient
    for (s = -range; s <= range; s++) {
        max_response = 0.0f;

        for (t = -backward; t <= forward; t++) {
            x = cvRound(p.x + t * dx + s * nx);
            y = cvRound(p.y + t * dy + s * ny);

            // Boundary Check
            if (x <= 0 || x >= width - 1 || y <= 0 || y >= height - 1) continue;

            // Magnitude Check
            if (val[y * width + x] < edge_threshold) continue;

            // Gradient Direction
            rad = (float)(dir[y * width + x] * M_PI / 180.0);
            gx = cos(rad);
            gy = sin(rad);

            // Direction Similarity
            response = fabs(dx * gx + dy * gy);
            if (response < angle_threshold) continue;

            // Gradient Response
            response *= val[y * width + x];
            if (response > max_response) max_response = response;
        }

        response_sum += max_response;
    }

    return response_sum / (2 * range + 1);
}

void Pointing_Direction(Mat img, Mat EdgeImage, Rect handROI, Point tip, Point base) {
    int height = img.rows;
    int width = img.cols;
    int x, y, t;

    float dx, dy;
    float length;

    Point end, hit;
    bool edgeFound = false;

    // Direction Vector
    dx = (float)(tip.x - base.x);
    dy = (float)(tip.y - base.y);
    length = sqrt(dx * dx + dy * dy);

    if (length == 0.0f) return;

    // Normalization
    dx /= length;
    dy /= length;

    end = tip;

    // Ray Tracking
    for (t = 0; ; t++) {
        x = cvRound(tip.x + t * dx);
        y = cvRound(tip.y + t * dy);

        if (x < 0 || x >= width || y < 0 || y >= height) break;

        end = Point(x, y);

        // Exclude Hand ROI
        if (x >= handROI.x && x < handROI.x + handROI.width &&
            y >= handROI.y && y < handROI.y + handROI.height) continue;

        // Edge Intersection
        if (!edgeFound && EdgeImage.at<uchar>(y, x) == 255) {
            hit = Point(x, y);
            edgeFound = true;
        }
    }

    // Display Center Axis
    line(img, base, tip, Scalar(0, 255, 0), 2);

    // Display Pointing Direction
    line(img, tip, end, Scalar(0, 255, 255), 2);

    // Display Tip & Base
    circle(img, tip, 4, Scalar(0, 0, 255), -1);
    circle(img, base, 4, Scalar(255, 0, 0), -1);

    // Display Valid Object
    if (edgeFound) {
        if (Object_BFS(img, EdgeImage, handROI, hit)) {
            // Display Edge Intersection
            circle(img, hit, 6, Scalar(0, 0, 255), 2);
        }
    }
}

void Object_Gradient(Mat input, Mat& EdgeImage) {
    int height = input.rows;
    int width = input.cols;
    int x, y;

    float edge_threshold = 40.0f;

    int* ix;
    int* iy;
    float* val;

    ix = (int*)calloc(height * width, sizeof(int));
    iy = (int*)calloc(height * width, sizeof(int));
    val = (float*)calloc(height * width, sizeof(float));

    EdgeImage = Mat(height, width, CV_8UC1, Scalar(0));

    // Gradient
    Gradient(input, height, width, ix, iy);

    // Magnitude
    Magnitude(height, width, val, ix, iy);

    // Edge Detection
    for (y = 1; y < height - 1; y++) {
        for (x = 1; x < width - 1; x++) {
            if (val[y * width + x] >= edge_threshold) {
                EdgeImage.at<uchar>(y, x) = 255;
            }
        }
    }

    imshow("Object Edge", EdgeImage);

    free(ix);
    free(iy);
    free(val);
}

bool Object_BFS(Mat img, Mat EdgeImage, Rect handROI, Point hit) {
    int height = EdgeImage.rows;
    int width = EdgeImage.cols;

    if (hit.x < 0 || hit.x >= width || hit.y < 0 || hit.y >= height) return false;
    if (EdgeImage.at<uchar>(hit.y, hit.x) != 255) return false;

    int V = height * width;

    int* check = (int*)calloc(V, sizeof(int));
    int* queue = (int*)calloc(V, sizeof(int));

    int front = 0, rear = 0;
    int i, j, v;
    int x, y, xx, yy;

    Mat ObjectImage(height, width, CV_8UC1, Scalar(0));

    // Start Point
    i = hit.y * width + hit.x;

    // put(i)
    queue[rear++] = i;
    check[i] = 1;

    // BFS
    while (front < rear) {
        // get()
        v = queue[front++];
        x = v % width;
        y = v / width;

        // Reject Boundary Component
        if (x <= 1 || x >= width - 2 || y <= 1 || y >= height - 2) {
            imshow("Object BFS", ObjectImage);

            free(check);
            free(queue);

            return false;
        }

        // Search 8-neighbor
        for (yy = y - 1; yy <= y + 1; yy++) {
            for (xx = x - 1; xx <= x + 1; xx++) {
                if (xx < 0 || xx >= width || yy < 0 || yy >= height) continue;

                // Exclude Hand ROI
                if (xx >= handROI.x && xx < handROI.x + handROI.width &&
                    yy >= handROI.y && yy < handROI.y + handROI.height) continue;

                j = yy * width + xx;

                if (EdgeImage.at<uchar>(yy, xx) == 255 && check[j] == 0) {
                    // put(j)
                    queue[rear++] = j;
                    check[j] = 1;
                }
            }
        }
    }

    // Display Connected Edge
    for (i = 0; i < rear; i++) {
        x = queue[i] % width;
        y = queue[i] / width;

        ObjectImage.at<uchar>(y, x) = 255;
        img.at<Vec3b>(y, x) = Vec3b(255, 0, 255);
    }

    imshow("Object BFS", ObjectImage);

    free(check);
    free(queue);

    return true;
}