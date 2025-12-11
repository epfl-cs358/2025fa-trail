#include <Servo.h>
#include <Arduino.h>
#include <AccelStepper.h>
#define SmallMotorInterfaceType 4


const int stepsPerRevolution = 2048;
//Steps per revolution, this moves 3 cm irl

//-----Actuators-----
Servo clawServo;
const int servoPin = 6;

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


/* const int stepPinLift = 1;
const int dirPinLift = 2; */

const int switchClawPin = 12;
const int switchLiftPin = 13;
const int switchSlidePin = 14;

int switchClawState = 0;
int switchLiftState = 0;
int switchSlideState = 0;
States state = Start;

const int angle_open_claw = 90;
const int angle_closed_claw = 0;

const int RailSpeed = 15;
const int MaxRailSpeed = 15;
const int SlidingSpeed = 15;
const int MaxSlidingSpeed = 15;
const int LiftingSpeed = 15;
const int MaxLiftingSpeed = 15;

const int SlideMaxSteps = 1000; //TODO CHANGE MESURE THE ACTUAL NUMBER OF MAXSTEP IRL
const int SlideSwitchSideStep = 350; //TODO CHANGE MESURE THE ACTUAL NUMBER OF STEP FROM SWITCH SIDE
const int SlideNonSwitchSideStep = 750;//TODO CHANGE MESURE THE ACTUAL NUMBER OF STEP FROM NON SWITCH SIDE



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

//Container and Cart id
const int YellowContainer = 0;
const int GreyContainer = 1;
const int Cart1 = 2;
const int Cart2 = 3;

//Idle commands 


struct IdleCommand {
  int idContainer; // container name
  int idcargoPosition;
  int idcargoDestination;
};
IdleCommand command = {0,0,0};


bool targetmissing;


void setup() {
  Serial.begin(9600);
  delay(1000);
  Serial.println("Trail is starting");
  emergencyStop = false;

  //pins switches
  pinMode(switchClawPin, INPUT); //TODO set up pull down resistors
  pinMode(switchSlidePin, INPUT);
  pinMode(switchLiftPin, INPUT);


  clawServo.attach(servoPin);
  clawServo.write(angle_open_claw);

  Sliding.setMaxSpeed(MaxSlidingSpeed);
  Sliding.setAcceleration(200);




/*   //pins steppers //TODO check if we need more for setup
  pinMode(stepPinLift, OUTPUT);
  pinMode(dirPinLift, OUTPUT);
  pinMode(enablePinLift, OUTPUT);
 */

  //Stepper's speeds
  Rail.setSpeed(RailSpeed);
  Sliding.setSpeed(SlidingSpeed);
}


// ================== EMERGENCY ==================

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

  Rail.stop();
  Sliding.stop();
  Lifting.stop();

  Rail.disableOutputs();
  Sliding.disableOutputs();
  Lifting.disableOutputs();

  Serial.println("STOP");
}


// ================== MOVEMENT ==================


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

void lift_claw(Elevation_mecanism_direction direction, Elevation_state_up upState){ // To think about : Put position (enum) to elevate always to the same position and be able to move the claw properly
  if (direction == Down) {
    // Lifting.setSpeed(LiftingSpeed);
    switchClawState  = digitalRead(switchClawPin);
    while (switchClawState == LOW) {
      switchClawState = digitalRead(switchClawPin);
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
      switchLiftState = digitalRead(switchLiftPin);
      while(switchLiftState == LOW){
        switchLiftState = digitalRead(switchLiftPin);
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

void sliding_mecanism_movement(int delta_x){
  pos_x += delta_x;
  Sliding.moveTo(pos_x + delta_x);
  while (Sliding.distanceToGo() != 0) {
    Sliding.run();
    check_serial_for_alert();
    if (emergencyStop == true){
        return;
    }
  }
}

void structure_movement(int delta_y){
  pos_y += delta_y;
  Rail.moveTo(pos_y + delta_y);
  while (Rail.distanceToGo() != 0) {
    Rail.run();
    check_serial_for_alert();
    if(emergencyStop == true){
      return;
    }
  }
}



// ================== CALIBRATION ==================


void do_calibration(){
  Sliding.setAcceleration(0);
  Sliding.setSpeed(-SlidingSpeed);// choose direction +/-

  while (digitalRead(switchSlidePin) == LOW) { // change to match right pin
    Sliding.runSpeed();
    check_serial_for_alert();
    if (emergencyStop) return;
  }
  Sliding.stop();
  Sliding.setCurrentPosition(0);
  pos_x = 0;

  Elevation_mecanism_direction direction = Up;
  Elevation_state_up upState = ToTheTop;
  lift_claw(direction,upState);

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
    String line = Serial.readStringUntil('\n');
    line.trim();

    if (line.equalsIgnoreCase("continue")) {
      Serial.println("Continue received, exiting loop.");
      break; //leave loop if continue is sent from espcam
    }

    int id, side, dy;
    int parsed = sscanf(line.c_str(), "%d %d %d", &id, &side, &dy);

    if (parsed == 3 && id >= 0 && id < 32) {
      tagsList[id].id     = id;
      tagsList[id].side   = side;
      tagsList[id].deltaY = dy;
      tagCount++;
    } else {
      Serial.print("Invalid tag line: ");
      Serial.println(line);
    }
  }
  Serial.print("Total tags collected: ");
  Serial.println(tagCount);
}


// ================== IDLE STATE  ==================


void do_idle(){
  Serial.println("IDLE: waiting for command: <idContainer> <idcargoPosition> <idcargoDestination>");
  Serial.println("idContainer must be 0 or 1");
  Serial.println("idcargoPosition and idcargoDestination must be 2 or 3");

  while (true) {
    while (!Serial.available()) {
      delay(5);
    }
    String line = Serial.readStringUntil('\n');
    line.trim();

    int c, pos, dest;
    int parsed = sscanf(line.c_str(), "%d %d %d", &c, &pos, &dest);

    if (parsed != 3) {
      Serial.print("Invalid format (need 3 ints): ");
      Serial.println(line);
      continue;
    }

    bool firstIdIsContainer = (c == YellowContainer || c == GreyContainer);
    bool secondIdIsCart = (pos == Cart1 || pos == Cart2);
    bool thirdIdIsCart = (dest == Cart1 || dest == Cart2);

    if ( firstIdIsContainer && secondIdIsCart && thirdIdIsCart){
      command.idContainer = c;
      command.idcargoPosition = pos;
      command.idcargoDestination = dest;

      Serial.print("Valid command: container:");
      Serial.print(c);
      Serial.print(" goes from cargo:");
      Serial.print(pos);
      Serial.print(" to cargo:");
      Serial.println(dest);
      break;

    } else {
      Serial.print("Invalid IDs: ");
      Serial.println(line);
      Serial.println("  container must be 0/1, cargos must be 2/3.");
    }
  }
  
}

// ================== SEARCHING STATES ==================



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
      do_idle();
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

  switchClawState = digitalRead(switchClawPin);
  switchLiftState = digitalRead(switchLiftPin);
  switchSlideState = digitalRead(switchSlidePin);

}
