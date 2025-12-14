import cv2
import numpy as np
import time
from pupil_apriltags import Detector
import socket
import math
import subprocess
import re
from enum import Enum
#from scapy.all import srp, Ether, ARP

def getSide(pos):
    '''
    Returns on which side of the image is the tag, either the side where there is the switch on the upper rail, either not this one
    
    :param pos: Position of the center of the tag {x, y}
    :return side: 'S' for switch-side, 'N' for not switch-side
    '''
    delta = pos[0] - (width / 2)
    side = ''
    if delta < 0:
        side = 'S'
    else:
        side = 'N'

    return side

def getYDeltaFromCenter(pos):
    '''
    Returns the distance from the center to the tag (signed)
    
    :param pos: Position of the center of the tag {x, y}
    :return corners: array of corners
    '''
    VIEW_SIZE = 415 # size of everything in the view from POV in y-axis, in mm
    deltaPixel = pos[1] - (height / 2) # Delta between center and tag, in pixels
    #tag_size_px = abs(corners[2][1] - corners[1][1])
    delta = (VIEW_SIZE * deltaPixel) / frame.shape[0]
    return int(delta)

def sendToESP32Cam(text):
    '''
    Sends a string to the ESP32 Cam
    
    :param text: the string to send
    '''
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as theSocket:
        theSocket.connect((IP, serverPort))
        theSocket.sendall(text.encode())
        print(f"Data sent: {text}")
    time.sleep(1)

def getIP(macAdress):
    '''
    Returns the IP of a device
    
    :param macAdress: the macAdress
    '''
    try:
        macAdress = macAdress.lower().replace(':', '-')
        # Run arp -a to get ARP table
        result = subprocess.run(['arp', '-a'], capture_output=True, text=True, timeout=5)
        for line in result.stdout.split('\n'):
            if macAdress in line.lower():
                # Extract IP address (format varies by OS)
                match = re.search(r'(\d+\.\d+\.\d+\.\d+)', line)
                if match:
                    return match.group(1)
    except:
        print('Error: Could not find IP Adress of the ESP32-CAM')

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

class State(Enum):
    START = 0
    CALIBRATION = 1
    IDLE = 2

# A bunch of constants
MAC_ADRESS = '30:C6:F7:51:79:A0'
IP = getIP(MAC_ADRESS)
print(IP)
serverPort = 50
URL = "http://" + IP
cap = cv2.VideoCapture(URL + ":81/stream")
width = cap.get(cv2.CAP_PROP_FRAME_WIDTH)
height = cap.get(cv2.CAP_PROP_FRAME_HEIGHT)
id_discovered = []
waitingForNewFrames = False
framesWaited = 0
terminalIsStopping = False # Set to True if a Stop-Signal is sent to the terminal but isn't stopped
tagsInProcess = []
numTagsToScan = 0
FINAL_ID = 5 # tag_id for the final id

# Check if camera opened successfully
if not cap.isOpened():
    print("Error: Could not open video stream")
    exit()

print("Camera opened successfully. Press 'q' to quit.")
state = State.START
sendToESP32Cam('START')

frame_count = 0
while True:
    ret, frame = cap.read()
    frame = cv2.flip(frame, 1)
    if not ret:
        print("Failed to grab frame")
        break
    
    frame_count += 1

    # For when we are waiting for new frames
    if waitingForNewFrames:
        framesWaited += 1
    
    gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
    gray = cv2.equalizeHist(gray)
    gray = cv2.GaussianBlur(gray, (3,3), 0)

    detections = detector.detect(gray, estimate_tag_pose=False, camera_params=None, tag_size=None)

    match state:
        case State.START:
            print('--- TRail Fancy Software v0.0.1 ---\n')
            print('How many containers are we working with today?\n')
            numContainers = input()
            print('And how many carts?\n')
            numCarts = input()
            print('Thanks! Computing smart things...\n')
            numTagsToScan = int(numContainers) + int(numCarts) + 2 # one for the start tag, one for the finish tag
            print('Starting calibration...')
            state = State.CALIBRATION

        case State.CALIBRATION:
            for detection in detections:
                tag_id = detection.tag_id
                center = detection.center
                corners = detection.corners

                #if (tag_id not in id_discovered) or waitingForNewFrames:
                if tag_id not in id_discovered:
                    if tag_id not in tagsInProcess:
                        tagsInProcess.append(tag_id) #Add the id to the 'queue'
                        waitingForNewFrames = True

                    if not terminalIsStopping:
                        terminalIsStopping = True
                        sendToESP32Cam('STOP')
                        #print("stop the terminal!!")
                        # SEND STOP COMMAND
                    
                    if framesWaited == 60: # We waited enough
                        # We waited enough, set back to default values
                        framesWaited = 0

                        time.sleep(1)   # I'm fairly convinced that the ESP32-CAM doesn't like
                                        # receiving too much data too quickly, so here is a small sleep

                        # Compute values to send
                        side = getSide(detection.center)
                        deltaY = getYDeltaFromCenter(detection.center)
                        stringToSend = f"TAG {tag_id} {side} {deltaY}"

                        # Add id to discovered
                        id_discovered.append(tag_id)
                        sendToESP32Cam(stringToSend)
                        time.sleep(1)

                        tagsInProcess.remove(tag_id)

                        if len(tagsInProcess) == 0: # Queue is empty, we can go now
                            terminalIsStopping = False 
                            waitingForNewFrames = False
                            if len(id_discovered) != numTagsToScan:
                                sendToESP32Cam('CONTINUE') # We still have things to scan
                            else:
                                sendToESP32Cam('IDLE') # Everything is scanned, yippi
                                state = State.IDLE
            
                # Draw on frame
                int_corners = np.array(corners, dtype=np.int32)
                cv2.polylines(frame, [int_corners], True, (0, 255, 0), 2)
                cv2.circle(frame, (int(center[0]), int(center[1])), 5, (0, 0, 255), -1)
                cv2.putText(frame, f"ID: {tag_id}", 
                            (int(center[0]) - 20, int(center[1]) - 20),
                            cv2.FONT_HERSHEY_SIMPLEX, 0.6, (255, 0, 0), 2)

        case State.IDLE:
            print('Input a command: [Tag ID Target] [Tag ID Destination] \n')
            userInput = input()
            userInputs = userInput.split(' ')
            if len(userInputs) != 2:
                print('Wrong command. Please try again. \n')
            else:
                try:
                    targetID = int(userInputs[0])
                    destinationID = int(userInputs[1])
                    if targetID not in id_discovered:
                        print('Target ID unknown. Please try again.\n')
                    elif destinationID not in id_discovered:
                        print('Destination ID unknown. Please try again.\n')
                    else:
                        sendToESP32Cam(f'CMD {targetID} {destinationID}')
                except:
                    print("Something went wrong. Please try again.\n")
    
    cv2.imshow('TRail Fancy Software v0.0.1', frame)
    
    if cv2.waitKey(1) & 0xFF == ord('q'):
        break

cap.release()
cv2.destroyAllWindows()