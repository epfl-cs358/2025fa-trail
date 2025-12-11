#include <Servo.h>
#include <Arduino.h>
#include <AccelStepper.h>
define SmallMotorInterfaceType 4


const int stepsPerRevolution = 2048;
//Steps per revolution, this moves 3 cm irl

-----Actuators-----
Servo clawServo;
const int servoPin = 3;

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


const int stepPinLift = 1;
const int dirPinLift = 2;
const int switchClawPin = 3;
const int switchLiftPin = 4;
const int switchSlidePin = 5;


const int angle_open_claw = 90;
const int angle_closed_claw = 0;

const int RailSpeed = 15;
const int MaxRailSpeed = 15;
const int SlidingSpeed = 15;
const int MaxSlidingSpeed = 15;

const int SlideMaxSteps = 1000; //TODO CHANGE MESURE THE ACTUAL NUMBER OF MAXSTEP IRL
const int SlideSwitchSideStep = 350; //TODO CHANGE MESURE THE ACTUAL NUMBER OF STEP FROM SWITCH SIDE
const int SlideSwitchSideStep = 750;//TODO CHANGE MESURE THE ACTUAL NUMBER OF STEP FROM NON SWITCH SIDE

int switchClawState = 0;
int switchRailState = 0;
int switchSlideState = 0;
States state = Start;

int nb_containers = 0;

int pos_x = 0;//?
int pos_y = 0;///?

// To stop if theres a problem with the motors
bool emergencyStop;

// To store all info on different tags we get
struct TagInfo {
  int id;
  int side;
  int deltaY;
};

TagInfo tagsList[32];
int tagCount = 0;   // number of tags received so far

// Two different state of side, whether its on the side of the switch or not
const int SwitchSide = 0;
const int NonSwitchSide = 1;


void setup() {
  Serial.begin(9600);
  delay(1000);
  Serial.println("Trail is starting");
  emergencyStop = false;

  //pins switches
  pinMode(switchClawPin, INPUT); //TODO set up pull down resistors
  pinMode(switchSlidePin, INPUT);
  pinMode(switchRailPin, INPUT);


  clawServo.attach(servoPin);
  clawServo.write(angle_open_claw);

  Sliding.setMaxSpeed(MaxSlidingSpeed);
  Sliding.setAcceleration(200);




  //pins steppers //TODO check if we need more for setup
  pinMode(stepPinLift, OUTPUT);
  pinMode(dirPinLift, OUTPUT);
  pinMode(enablePinLift, OUTPUT);


  //Stepper's speeds
  Rail.setSpeed(RailSpeed);
  Sliding.setSpeed(SlidingSpeed);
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
    // Lifting.setSpeed(LiftingSpeed);
    switch1State = digitalRead(switchClawtPin);
    while (switch1State == LOW) {
      switch1State = digitalRead(switchClawPin);
      Lifting.runSpeed();
      check_serial_for_alert();
        if(emergencyStop == true){
          return;
        }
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




void do_calibration(){
  Sliding.setAcceleration(0);
  Sliding.setSpeed(-SlidingSpeed);// choose direction +/-

  while (digitalRead(switch3Pin) == LOW) { // change to match right pin
    Sliding.runSpeed();
    check_serial_for_alert();
    if (emergencyStop) return;
  }
  Sliding.stop();
  Sliding.setCurrentPosition(0);
  pos_x = 0;


  Lifting.setSpeed(+LiftingSpeed); // choose direction +/-
  while (digitalRead(switch1Pin) == LOW) {  // change to match right pin
    Lifting.runSpeed();
    check_serial_for_alert();
    if (emergencyStop) return;
  }
  Lifting.stop();
  Lifting.setCurrentPosition(0);

  calibration_cam_instruction();



}
void calibration_cam_instruction(){
  Serial.println("ready");
  tagCount = 0;

  while (true){
    while (!Serial.available()) {
      delay(5);
    }
    String line = Serial.readStringUntil("\n");
    line.trim;

    if (line.equalsIgnoreCase("continue")) {
      Serial.println("Continue received, exiting loop.");
      break; //leave loop if continue is sent from espcam
    }

    int id, side, dy;
    int parsed = sscanf(line.c_str(), "%d %d %d", &id, &side, &dy);

    if (parsed == 3){
      tagsList[tagCount].id = id;
      tagsList[tagCount].side = side;
      tagsList[tagCount].deltaY = dy;
      tagCount++;
    }
  }
  Serial.print("Total tags collected: ");
  Serial.println(tagCount);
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
       do_calibration();
       state = Idle;
      break;

    case Idle:

      state = Searching_f1;
      break;

    case Searching_f1:
      if (targetmissing){
        state = Searching_b1;
      } else {
        state = Grab;
      }
      break;

    case Searching_b1:
      if (targetmissing){
        state = Idle;
      } else {
        state = Grab;
      }
      break;

    case Grab:
      state = Searching_f2;
      break;

    case Searching_f2:
      if (targetmissing){
          state = Searching_b2;
        } else {
          state = Drop;
        }
      break;

    case Searching_b2:
      if (targetmissing){
        state = Put_Back;
      } else {
        state = Grab;
      }
      break;

    case Drop:
      state = Idle;
      break;

    case Put_Back:
      state = Searching_f2;
      break;

    case Maintenance:
      break;
  }
  // put your main code here, to run repeatedly:

  switch2State = digitalRead(switch2Pin);
  switch3State = digitalRead(switch3Pin);

}
