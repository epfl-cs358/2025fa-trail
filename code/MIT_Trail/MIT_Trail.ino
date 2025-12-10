#include <Stepper.h>
#include <Servo.h>
//#include <AccelStepper.h>
// #include <MultiStepper.h>
// #define SmallMotorInterfaceType 4
//

const int stepsPerRevolution = 2048;
//Steps per revolution, this moves 3 cm irl

-----Actuators-----
Servo myservo;
const int servoPin = 3;

// AccelStepper Rail(SmallMotorInterfaceType, 8, 10, 9, 11);
// AccelStepper Sliding(SmallMotorInterfaceType, 2, 4, 3, 5);
// AccelStepper Lifting(AccelStepper::DRIVER, 12, 13);

Stepper Rail(SmallMotorInterfaceType, 31, 35, 33, 37);
Stepper Sliding(SmallMotorInterfaceType, 23, 25, 27, 29);
//Stepper Lifting(AccelStepper::DRIVER, 2 step, 5 dir); 8 enable pin for stepper

-------------------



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

const int stepPinLift = 1;
const int dirPinLift = 2;
const int switchClawPin = 3;
const int switchLiftPin = 4;
const int switchSlidePin = 5;

const int angle_open_claw = 90;
const int angle_closed_claw = 0;

const int RailSpeed = 15;
const int SlidingSpeed = 15;

int switchClawState = 0;
int switchRailState = 0;
int switchSlideState = 0;
States state = Start;

int nb_containers = 0;

int pos_x = 0;//?
int pos_y = 0;///?











void setup() {
  Serial.begin(9600);
  delay(1000);
  Serial.println("Trail is starting");

  //pins switches
  pinMode(switchClawPin, INPUT); //TODO set up pull down resistors
  pinMode(switchSlidePin, INPUT);
  pinMode(switchRailPin, INPUT);

  //pins leds


  //pins steppers //TODO check if we need more for setup
  pinMode(stepPinLift, OUTPUT);
  pinMode(dirPinLift, OUTPUT);
  pinMode(enablePinLift, OUTPUT);


  //Stepper's speeds
  Rail.setSpeed(RailSpeed);
  Sliding.setSpeed(SlidingSpeed);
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

void sliding_mecanism_movement(int decalage_x){
  // Sliding.moveTo(pos_x + decalage_x);
  // if (Sliding.distanceToGo() != 0) {
  //   Sliding.run();
  // }

  Sliding.step(xxxx); //MOVES in one dir if positive in the other if negative
  //we will have to store the quantity of steps in order to track our posiition
  delay(100);
}

void lift_claw(Elevation_mecanism_direction direction, Elevation_state_up upState){ // To think about : Put position (enum) to elevate always to the same position and be able to move the claw properly
  if (direction == Down) {
    // Lifting.setSpeed(LiftingSpeed);
    switch1State = digitalRead(switchClawtPin);
    while (switch1State == LOW) {
      switch1State = digitalRead(switchClawPin);
      Lifting.runSpeed();
    }
    //Lifting.stop(); //TODO not sure we need this line
    Serial.println("Claw down !");
  }
  if (direction == Up) {
    Lifting.setSpeed(-LiftingSpeed);
    if (upState == ToBeMoved) {
      Lifting.moveTo(0); // Have to be set in the calibration phrase to be able to always be at a position that permit the claw to move with the container freely
      if (Lifting.distanceToGo() != 0) {
        Lifting.run();
      }
      Serial.println("Claw ready to be moved !");
    }
    else if (upState == ToTheTop) {
      switch2State = digitalRead(switch2Pin);
      while(switch2State == LOW){
        switch2State = digitalRead(switch2Pin);
        Lifting.runSpeed();
      }
      Lifting.stop();
      Serial.println("Claw stopped at max height");
    }
  }
}

void structure_movement(int decalage_y){
  Rail.moveTo(pos_y + decalage_y);
  if (Rail.distanceToGo() != 0) {
    Rail.run();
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
