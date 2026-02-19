import cv2
import time
import sys

# Constants
FACE_CASCADE_PATH = 'haarcascade_frontalface_default.xml'
EYE_CASCADE_PATH = 'haarcascade_eye.xml'
MAX_SLEEP_FRAMES = 30

def main():
    # Initialize Camera
    cap = cv2.VideoCapture(0)
    if not cap.isOpened():
        print("Error: Could not open camera.")
        sys.exit(1)

    # Load Cascades
    face_cascade = cv2.CascadeClassifier(FACE_CASCADE_PATH)
    eye_cascade = cv2.CascadeClassifier(EYE_CASCADE_PATH)

    if face_cascade.empty() or eye_cascade.empty():
        print("Error: Could not load Haar Cascades. Check XML paths.")
        sys.exit(2)

    frame_counter = 0
    sleep_frame_counter = 0
    # Status: 0 = No Face, 1 = Awake, 2 = Sleeping
    current_status = 0
    
    print("Sleep Detector Started. Press 'q' or 'ESC' to quit.")

    while True:
        ret, frame = cap.read()
        if not ret:
            break

        frame_counter += 1
        gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)

        # Detect Faces
        faces = face_cascade.detectMultiScale(
            gray,
            scaleFactor=1.1,
            minNeighbors=3,
            minSize=(30, 30)
        )

        face_detected = len(faces) > 0
        detected_eyes_count = 0

        if face_detected:
            # Default to AWAKE if face is present, unless proven sleeping
            if current_status != 2:
                current_status = 1
            
            # Process the first face
            (x, y, w, h) = faces[0]
            
            # Draw face rectangle (Green)
            cv2.rectangle(frame, (x, y), (x+w, y+h), (0, 255, 0), 2)

            # Detect eyes within the face ROI
            roi_gray = gray[y:y+h, x:x+w]
            roi_color = frame[y:y+h, x:x+w]
            
            eyes = eye_cascade.detectMultiScale(
                roi_gray,
                scaleFactor=1.1,
                minNeighbors=3,
                minSize=(20, 20)
            )
            
            detected_eyes_count = len(eyes)

            # Draw eyes (Blue)
            for (ex, ey, ew, eh) in eyes:
                cv2.rectangle(roi_color, (ex, ey), (ex+ew, ey+eh), (255, 0, 0), 1)

            # Check Logic
            if detected_eyes_count >= 2:
                current_status = 1 # AWAKE
                sleep_frame_counter = 0
            else:
                sleep_frame_counter += 1
                if sleep_frame_counter > MAX_SLEEP_FRAMES:
                    current_status = 2 # SLEEPING!
        else:
            current_status = 0 # No Face
            # sleep_frame_counter = 0 # Optional reset

        # Draw Overlay
        draw_overlay(frame, current_status, sleep_frame_counter, frame_counter)

        cv2.imshow('Sleep Detector', frame)

        key = cv2.waitKey(30) & 0xFF
        if key == ord('q') or key == 27: # q or ESC
            break
        elif key == ord('s'):
            cv2.imwrite("snapshot.jpg", frame)
            print("Snapshot saved as snapshot.jpg")
            
        # Log status every 30 frames
        if frame_counter % 30 == 0:
            status_str = "SLEEPING!" if current_status == 2 else ("AWAKE" if current_status == 1 else "NO FACE")
            print(f"[Frame {frame_counter}] Status: {status_str} | Sleep Frames: {sleep_frame_counter}")

    # Cleanup
    cap.release()
    cv2.destroyAllWindows()

def draw_overlay(frame, status, sleep_counter, frame_counter):
    font = cv2.FONT_HERSHEY_SIMPLEX
    
    if status == 0:
        cv2.putText(frame, "No face detected", (20, 40), font, 0.7, (0, 255, 255), 2) # Yellow
    elif status == 1:
        cv2.putText(frame, "AWAKE", (20, 40), font, 0.7, (0, 255, 0), 2) # Green
    elif status == 2:
        cv2.putText(frame, "SLEEPING!", (20, 40), font, 0.7, (0, 0, 255), 2) # Red

    cv2.putText(frame, f"Frames: {frame_counter}", (20, 430), font, 0.7, (255, 255, 255), 2)
    
    if sleep_counter > 0:
        cv2.putText(frame, f"Sleep Frames: {sleep_counter}", (20, 460), font, 0.7, (100, 100, 255), 2)

if __name__ == "__main__":
    main()
