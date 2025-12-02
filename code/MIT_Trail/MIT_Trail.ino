#include <Stepper.h>
#include <Servo.h>
#include <AccelStepper.h>
#include <MultiStepper.h>
#define SmallMotorInterfaceType 4
#define LargeMotorInterfaceType 2

Servo myservo;

AccelStepper Rail(SmallMotorInterfaceType, 8, 10, 9, 11);
AccelStepper Sliding(SmallMotorInterfaceType, 2, 4, 3, 5);
AccelStepper Lifting(LargeMotorInterfaceType, 13, 15, 14, 16);

enum States {
  Start,
  Calibration,
  Idle,
  Searching_f1,
  Searching_b1,
  Grab, 
  Searching_f2,
  Searching_b2,
  Drop,
  Put_Back,
  Maintenance
};

enum Claw_states{
  Open,
  Close
};

const int stepPin = 1;
const int dirPin = 2;
const int switch1Pin = 3;
const int switch2Pin = 4;
const int switch3Pin = 5;

const int angle_open_claw = 90;
const int angle_closed_claw = 0;

int switch1State = 0;
int switch2State = 0;
int switch3State = 0;
States state = Start;

int nb_containers = 0;

void setup() {
  Serial.begin(9600);
  Serial.println("Trail is starting");
  // put your setup code here, to run once:
  pinMode(switch1Pin, INPUT);
  pinMode(switch2Pin, INPUT);
  pinMode(switch3Pin, INPUT);

  Rail.setMaxSpeed(600);
  Rail.setAcceleration(200);

  Sliding.setMaxSpeed(600);
  Sliding.setAcceleration(200);

  Lifting.setMaxSpeed(600);
  Lifting.setAcceleration(200);

}

void close_open_claw(Claw_states desiredState){
  if(desiredState == Open){
    myservo.write(map(angle_open_claw, 0 , 270, 0, 180));
    //delay(1000); //optional
    Serial.println("Claw open !");
  }
  else if(desiredState == Close){
    myservo.write(map(angle_closed_claw, 0, 270, 0, 180));
    //delay(1000); //optional
    Serial.println("Claw closed !");
  }
  else{
    Serial.println("Error not a state");
  }
}

void move_along_rail(float cm, int way){

}

void lift_claw(float cm, int way){

}

void loop() {
  switch (state) {
    case Start:
      while (nb_containers <= 0) {
        Serial.print("How many containers : ");
        while (Serial.available() == 0) {} // wait for input
        nb_containers = Serial.parseInt();
      }
      state = Calibration;
      break;
    
    case Calibration:
      break;
    
    case Idle:
      break;
    
    case Searching_f1:
      break;
    
    case Searching_b1:
      break;
    
    case Grab:
      break;
    
    case Searching_f2:
      break;

    case Searching_b2:
      break;
    
    case Drop:
      break;
    
    case Put_Back:
      break;
    
    case Maintenance:
      break;
  }
  // put your main code here, to run repeatedly:
  switch1State = digitalRead(switch1Pin);
  switch2State = digitalRead(switch2Pin);
  switch3State = digitalRead(switch3Pin);

}
