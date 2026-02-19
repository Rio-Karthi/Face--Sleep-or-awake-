#include <stdio.h>
#include <opencv2/core/core_c.h>
#include <opencv2/highgui/highgui_c.h>
#include <opencv2/imgproc/imgproc_c.h>
// User requested objdetect.hpp, but this is a C file, so we use the C interface header.
#include <opencv2/objdetect/objdetect_c.h>

#define MAX_SLEEP_FRAMES 30

// --- Global Variables for Cascades to avoid passing them around too much in simple C ---
CvHaarClassifierCascade* faceCascade = NULL;
CvHaarClassifierCascade* eyeCascade = NULL;
CvMemStorage* storage = NULL;

const char* faceCascadePath = "haarcascade_frontalface_default.xml";
const char* eyeCascadePath = "haarcascade_eye.xml";

// --- Function Prototypes ---
CvCapture* initCamera();
int loadCascades();
void detectFaceAndEyes(IplImage* frame, int* sleepFrameCounter, int* currentStatusOp);
void drawOverlay(IplImage* frame, int status, int sleepCounter, int frameCounter);

// --- Main Function ---
int main() {
    CvCapture* capture = initCamera();
    if (!capture) {
        fprintf(stderr, "Error: Could not open camera.\n");
        return 1;
    }

    if (loadCascades() != 0) {
        fprintf(stderr, "Error: Could not load Haar Cascades. Check XML paths.\n");
        return 2;
    }

    storage = cvCreateMemStorage(0);
    
    cvNamedWindow("Sleep Detector", CV_WINDOW_AUTOSIZE);

    IplImage* frame = NULL;
    int frameCounter = 0;
    int sleepFrameCounter = 0;
    
    // Status: 0 = No Face, 1 = Awake, 2 = Sleeping
    int currentStatus = 0; 
    int key = 0;

    printf("Sleep Detector Started. Press 'q' or 'ESC' to quit.\n");

    while (1) {
        frame = cvQueryFrame(capture);
        if (!frame) break;

        frameCounter++;
        
        // Per-second status update (assuming approx 30fps, update every 30 frames)
        if (frameCounter % 30 == 0) {
            const char* statusStr = (currentStatus == 2) ? "SLEEPING!" : (currentStatus == 1 ? "AWAKE" : "NO FACE");
            printf("[Frame %d] Status: %s | Sleep Frames: %d\n", frameCounter, statusStr, sleepFrameCounter);
        }

        detectFaceAndEyes(frame, &sleepFrameCounter, &currentStatus);
        
        drawOverlay(frame, currentStatus, sleepFrameCounter, frameCounter);

        cvShowImage("Sleep Detector", frame);

        key = cvWaitKey(30); // ~30ms delay
        if (key == 'q' || key == 'Q' || key == 27) { // 27 is ESC
            break;
        } else if (key == 's' || key == 'S') {
            cvSaveImage("snapshot.jpg", frame, 0);
            printf("Snapshot saved as snapshot.jpg\n");
        }
    }

    // Cleanup
    if (faceCascade) cvReleaseHaarClassifierCascade(&faceCascade);
    if (eyeCascade) cvReleaseHaarClassifierCascade(&eyeCascade);
    if (storage) cvReleaseMemStorage(&storage);
    cvReleaseCapture(&capture);
    cvDestroyAllWindows();

    return 0;
}

// --- Helper Functions ---

CvCapture* initCamera() {
    printf("Initializing camera (index 0)...\n");
    return cvCreateCameraCapture(0);
}

int loadCascades() {
    printf("Loading cascades...\n");
    faceCascade = (CvHaarClassifierCascade*)cvLoad(faceCascadePath, 0, 0, 0);
    eyeCascade = (CvHaarClassifierCascade*)cvLoad(eyeCascadePath, 0, 0, 0);

    if (!faceCascade || !eyeCascade) {
        return -1;
    }
    return 0;
}

void detectFaceAndEyes(IplImage* frame, int* sleepFrameCounter, int* currentStatusOp) {
    if (!frame) return;

    // Detect faces
    cvClearMemStorage(storage);
    CvSeq* faces = cvHaarDetectObjects(
        frame,
        faceCascade,
        storage,
        1.1, // Scale factor
        3,   // Min neighbors
        0,   // Flags
        cvSize(30, 30), // Min size
        cvSize(0,0) // Max size
    );

    int detectedEyesCount = 0;
    int faceDetected = (faces && faces->total > 0);

    if (faceDetected) {
        // Default to AWAKE if face is present, unless proven sleeping
        if (*currentStatusOp != 2) *currentStatusOp = 1;

        // We only process the first detected face for simplicity
        CvRect* r = (CvRect*)cvGetSeqElem(faces, 0);
        
        // Draw face rectangle (Green)
        cvRectangle(frame, cvPoint(r->x, r->y), cvPoint(r->x + r->width, r->y + r->height), CV_RGB(0, 255, 0), 2, 8, 0);

        // Set Region of Interest (ROI) to the face
        cvSetImageROI(frame, *r);

        // Detect eyes within the face ROI
        CvSeq* eyes = cvHaarDetectObjects(
            frame,
            eyeCascade,
            storage,
            1.1,
            3,
            0,
            cvSize(20, 20),
            cvSize(0,0)
        );

        // Count eyes
        detectedEyesCount = (eyes ? eyes->total : 0);
        
        // Draw eye rectangles (Blue) - coordinates must be offset by ROI
        // Actually, since we set ROI, drawing functions operate in ROI coordinates.
        // But cvRectangle works on the ROI if set. Correct.
        for (int i = 0; i < detectedEyesCount; i++) {
             CvRect* e = (CvRect*)cvGetSeqElem(eyes, i);
             cvRectangle(frame, cvPoint(e->x, e->y), cvPoint(e->x + e->width, e->y + e->height), CV_RGB(0, 0, 255), 1, 8, 0);
        }

        // Reset ROI to full image
        cvResetImageROI(frame);

        // Check logic
        if (detectedEyesCount >= 2) {
            *currentStatusOp = 1; // AWAKE
            *sleepFrameCounter = 0; // Reset counter
        } else {
            // Less than 2 eyes detected
            *sleepFrameCounter = (*sleepFrameCounter) + 1;
            if (*sleepFrameCounter > MAX_SLEEP_FRAMES) {
                *currentStatusOp = 2; // SLEEPING!
            }
        }

    } else {
        *currentStatusOp = 0; // No Face
        *sleepFrameCounter = 0; // Reset sleep counter if face is lost? Or keep it?
        // Usually reset if face is lost to avoid alerts when walking away.
    }
}

void drawOverlay(IplImage* frame, int status, int sleepCounter, int frameCounter) {
    CvFont font;
    cvInitFont(&font, CV_FONT_HERSHEY_SIMPLEX, 0.7, 0.7, 0, 2, 8);

    char buf[64];
    
    // Status Text
    if (status == 0) {
        cvPutText(frame, "No face detected", cvPoint(20, 40), &font, CV_RGB(255, 255, 0));
    } else if (status == 1) {
        cvPutText(frame, "AWAKE", cvPoint(20, 40), &font, CV_RGB(0, 255, 0));
    } else if (status == 2) {
        cvPutText(frame, "SLEEPING!", cvPoint(20, 40), &font, CV_RGB(255, 0, 0));
    }

    // Frame Counters
    sprintf(buf, "Frames: %d", frameCounter);
    cvPutText(frame, buf, cvPoint(20, 430), &font, CV_RGB(255, 255, 255));

    if (sleepCounter > 0) {
        sprintf(buf, "Sleep Frames: %d", sleepCounter);
        cvPutText(frame, buf, cvPoint(20, 460), &font, CV_RGB(255, 100, 100));
    }
}
