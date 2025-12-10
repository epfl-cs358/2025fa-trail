#include <Servo.h>
#include <AccelStepper.h>
#define SmallMotorInterfaceType 4

Servo clawServo;

AccelStepper Rail(SmallMotorInterfaceType, 8, 10, 9, 11);
AccelStepper Sliding(SmallMotorInterfaceType, 2, 4, 3, 5);
AccelStepper Lifting(AccelStepper::DRIVER, 12, 13);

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

enum Elevation_mecanism_direction{
  Up,
  Down
};

enum Elevation_state_up{
  ToBeMoved,
  ToTheTop
};

const int switch1Pin = 3;
const int switch2Pin = 4;
const int switch3Pin = 5;

const int angle_open_claw = 90;
const int angle_closed_claw = 0;

const int RailSpeed = 600;
const int SlidingSpeed = 600;
const int LiftingSpeed = 600;

int switch1State = 0;
int switch2State = 0;
int switch3State = 0;
States state = Start;

int nb_containers = 0;

int pos_x = 0;
int pos_y = 0;

bool emergencyStop;

void setup() {
  Serial.begin(9600);
  Serial.println("Trail is starting");
  emergencyStop = false;
  // put your setup code here, to run once:
  pinMode(switch1Pin, INPUT);
  pinMode(switch2Pin, INPUT);
  pinMode(switch3Pin, INPUT);

  Rail.setMaxSpeed(RailSpeed);
  Rail.setAcceleration(200);

  clawServo.attach(servoPin);
  clawServo.write(angle_open_claw);

  Sliding.setMaxSpeed(SlidingSpeed);
  Sliding.setAcceleration(200);

  Lifting.setMaxSpeed(LiftingSpeed);
  Lifting.setAcceleration(200);


}

void check_serial_for_alert() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '!') {
      interrupt_problem();
    }
  }
}


void interrupt_problem() {
  emergencyStop = true;

  Rail.stop;
  Sliding.stop;
  Lifting.stop;

  Rail.disableOutputs();
  Sliding.disableOutputs();
  Lifting.disableOutputs();

  Serial.println("STOP");
}


void close_open_claw(Claw_states desiredState){
  check_serial_for_alert();
  if(emergencyStop == true){
    return;
  }
  if(desiredState == Open){
    clawServo.write(map(angle_open_claw, 0 , 270, 0, 180));
    Serial.println("Claw open !");
  }
  else if(desiredState == Close){
    clawServo.write(map(angle_closed_claw, 0, 270, 0, 180));
    Serial.println("Claw closed !");
  }
  else{
    Serial.println("Error not a state");
  }
}

void sliding_mecanism_movement(int decalage_x){
    Sliding.moveTo(pos_x + decalage_x);
    while (Sliding.distanceToGo() != 0) {
      Sliding.run();
      check_serial_for_alert();
      if (emergencyStop == true){
          return;
      }
    }
  }

void lift_claw(Elevation_mecanism_direction direction, Elevation_state_up upState){ // To think about : Put position (enum) to elevate always to the same position and be able to move the claw properly
  if (direction == Down) {
    Lifting.setSpeed(LiftingSpeed);
    switch1State = digitalRead(switch1Pin);
    while (switch1State == LOW) {
      switch1State = digitalRead(switch1Pin);
      Lifting.runSpeed();
      check_serial_for_alert();
        if(emergencyStop == true){
          return;
        }
    }
    Lifting.stop();
    Serial.println("Claw down !");
  }
  if (direction == Up) {
    Lifting.setSpeed(-LiftingSpeed);
    if (upState == ToBeMoved) {
      Lifting.moveTo(0); // Have to be set in the calibration phrase to be able to always be at a position that permit the claw to move with the container freely
      if (Lifting.distanceToGo() != 0) {
        Lifting.run();
      }
      Serial.println("Claw reqady to be moved !");
    }
    else if (upState == ToTheTop) {
      switch2State = digitalRead(switch2Pin);
      while(switch2State == LOW){
        switch2State = digitalRead(switch2Pin);
        Lifting.runSpeed();
        check_serial_for_alert();
        if(emergencyStop == true){
          return;
        }
      }
      Lifting.stop();
      Serial.println("Claw stopped at max height");
    }
  }
}

void structure_movement(int decalage_y){
  Rail.moveTo(pos_y + decalage_y);
  while (Rail.distanceToGo() != 0) {
    Rail.run();
    check_serial_for_alert();
    if(emergencyStop == true){
      return;
    }
  }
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

  switch2State = digitalRead(switch2Pin);
  switch3State = digitalRead(switch3Pin);

}
