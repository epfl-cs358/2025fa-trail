#include "esp_camera.h"
#include <WiFi.h>
#include "secrets.h"
#include <HardwareSerial.h>

// ===========================
// Select camera model in board_config.h
// ===========================
#include "board_config.h"

// Setup communication with arduino mega 
// through UART
#define RXD 3
#define TXD 1

HardwareSerial CamSerial(1); // UART1

#define LINE_BUFFER_LENGTH 128

// ===========================
// Enter your WiFi credentials - Credentials are in secrets.h, which is not on the repo
// ===========================
//const char *ssid = "societe"; 
//const char *password = "Saucisse9";

void startCameraServer();
void setupLedFlash();

// Setup the server part that will receive information
const int serverPort(50); // port 50 sounds nice
WiFiServer theServer(serverPort);
WiFiClient theClient;
bool clientConnected = false;

void setup() {
  Serial.begin(115200);
  //Serial.setDebugOutput(true);
  //Serial.println();

  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.frame_size = FRAMESIZE_QVGA;
  config.pixel_format = PIXFORMAT_JPEG;  // for streaming
  //config.pixel_format = PIXFORMAT_RGB565; // for face detection/recognition
  config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
  config.fb_location = CAMERA_FB_IN_PSRAM;
  config.jpeg_quality = 63;
  config.fb_count = 1;

  // if PSRAM IC present, init with UXGA resolution and higher JPEG quality
  //                      for larger pre-allocated frame buffer.
  if (config.pixel_format == PIXFORMAT_JPEG) {
    if (psramFound()) {
      config.jpeg_quality = 63;
      config.fb_count = 2;
      config.grab_mode = CAMERA_GRAB_LATEST;
    } else {
      // Limit the frame size when PSRAM is not available
      config.frame_size = FRAMESIZE_QVGA;
      config.fb_location = CAMERA_FB_IN_DRAM;
    }
  } else {
    // Best option for face detection/recognition
    config.frame_size = FRAMESIZE_240X240;
#if CONFIG_IDF_TARGET_ESP32S3
    config.fb_count = 2;
#endif
  }

#if defined(CAMERA_MODEL_ESP_EYE)
  pinMode(13, INPUT_PULLUP);
  pinMode(14, INPUT_PULLUP);
#endif

  // camera init
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    //Serial.printf("Camera init failed with error 0x%x", err);
    return;
  }

  sensor_t *s = esp_camera_sensor_get();
  // initial sensors are flipped vertically and colors are a bit saturated
  if (s->id.PID == OV3660_PID) {
    s->set_vflip(s, 1);        // flip it back
    s->set_brightness(s, 1);   // up the brightness just a bit
    s->set_saturation(s, -2);  // lower the saturation
  }
  // keep high framesize because why not
  if (config.pixel_format == PIXFORMAT_JPEG) {
    s->set_framesize(s, FRAMESIZE_QVGA);
  }

#if defined(CAMERA_MODEL_M5STACK_WIDE) || defined(CAMERA_MODEL_M5STACK_ESP32CAM)
  s->set_vflip(s, 1);
  s->set_hmirror(s, 1);
#endif

#if defined(CAMERA_MODEL_ESP32S3_EYE)
  s->set_vflip(s, 1);
#endif

// Setup LED FLash if LED pin is defined in camera_pins.h
#if defined(LED_GPIO_NUM)
  setupLedFlash();
#endif

  WiFi.begin(ssid, password);
  WiFi.setSleep(false);

  //Serial.print("WiFi connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    //Serial.print(".");
  }
  //Serial.println("");
  //Serial.println("WiFi connected");

  startCameraServer();

  Serial.print("Camera Ready! Use 'http://");
  Serial.print(WiFi.localIP());
  Serial.println("' to connect");

  String macAddress = WiFi.macAddress();
  Serial.print("MAC Address: ");
  Serial.println(macAddress);

  // Server thing
  theServer.begin();
  Serial.println("TCP Server started on port 50");

  // Initialize UART communication with Arduino Mega
  CamSerial.begin(115200, SERIAL_8N1, RXD, TXD); // RX=3, TX=1
  Serial.println("UART initialized for Arduino communication");
}

void loop() {
  // Check for new TCP client connections
  if (!clientConnected) {
    theClient = theServer.available();
    if (theClient) {
      clientConnected = true;
      Serial.println("New client connected");
    }
  }
  
  // If a client is connected
  if (clientConnected && theClient.connected()) {
    // Check for data from TCP client (Python script)
    if (theClient.available()) {
      String receivedData = theClient.readStringUntil('\n');
      receivedData.trim();
      if (receivedData.length() > 0) {
        Serial.println("From Python: " + receivedData);
        // Forward to Arduino via UART
        CamSerial.println(receivedData);
      }
    }
    
    // Check for data from Arduino via UART
    if (CamSerial.available()) {
      String arduinoData = CamSerial.readStringUntil('\n');
      arduinoData.trim();
      if (arduinoData.length() > 0) {
        Serial.println("From Arduino: " + arduinoData);
        // Forward to Python via TCP
        theClient.println(arduinoData);
      }
    }
  } else if (clientConnected && !theClient.connected()) {
    // Client disconnected
    clientConnected = false;
    Serial.println("Client disconnected");
  }
  
  delay(1000); // Small delay to prevent watchdog timer issues
}