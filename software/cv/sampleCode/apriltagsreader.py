import cv2
import numpy as np
import requests
from pupil_apriltags import Detector

# Initialize AprilTag detector
detector = Detector(
    families="tag25h9",
    nthreads=2,
    quad_decimate=0.3,
    quad_sigma=0.8,
    refine_edges=True,
    decode_sharpening=0.25,
    debug=0
)

URL = "http://10.210.165.87"
cap = cv2.VideoCapture(URL + ":81/stream")

# Check if camera opened successfully
if not cap.isOpened():
    print("Error: Could not open video stream")
    exit()

print("Camera opened successfully. Press 'q' to quit.")

frame_count = 0
while True:
    ret, frame = cap.read()
    frame = cv2.flip(frame, 1)
    if not ret:
        print("Failed to grab frame")
        break
    
    frame_count += 1
    
    # Print frame info occasionally
    if frame_count % 30 == 0:
        print(f"Frame {frame_count}, Size: {frame.shape}")
    
    gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
    gray = cv2.equalizeHist(gray)
    gray = cv2.GaussianBlur(gray, (3,3), 0)

    
    # Detect AprilTags
    detections = detector.detect(gray, estimate_tag_pose=False, camera_params=None, tag_size=None)
    
    if len(detections) == 0:
        # Print a message occasionally when no tags are detected
        if frame_count % 30 == 0:
            print("No AprilTags detected in this frame")
    else:
        print(f"Found {len(detections)} AprilTag(s)")
    
    for detection in detections:
        tag_id = detection.tag_id
        center = detection.center
        corners = detection.corners
        
        print(f"Tag ID: {tag_id}")
        print(f"Center: ({center[0]:.2f}, {center[1]:.2f})")
        print(f"Corners: {corners}")
        print("-" * 30)
        
        # Draw on frame
        int_corners = np.array(corners, dtype=np.int32)
        cv2.polylines(frame, [int_corners], True, (0, 255, 0), 2)
        cv2.circle(frame, (int(center[0]), int(center[1])), 5, (0, 0, 255), -1)
        cv2.putText(frame, f"ID: {tag_id}", 
                    (int(center[0]) - 20, int(center[1]) - 20),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.6, (255, 0, 0), 2)

    cv2.imshow('AprilTag Detection', frame)
    
    if cv2.waitKey(1) & 0xFF == ord('q'):
        break

cap.release()
cv2.destroyAllWindows()