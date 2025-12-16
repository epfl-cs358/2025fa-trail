#include <Servo.h>
#include <Arduino.h>
#include <AccelStepper.h>
#include <stdlib.h>
#define MotorInterfaceType 8


const int stepsPerRevolution = 2048;
//Steps per revolution, this moves 3 cm irl

//-----Actuators-----
Servo clawServo;
const int servoPin = 3;

AccelStepper Rail(MotorInterfaceType, 31, 35 , 33, 37);
AccelStepper Sliding(MotorInterfaceType, 23, 25, 27, 29);
AccelStepper Lifting(1, 2, 5);
#define ENABLE_PIN 8
#define L_S 10




enum States {
  Start,
  Calibration,
  Idle,
  TravelToPosition,
  TravelToDestination,
  Grab,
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

const int switchClawPin = 11;
const int switchLiftPin = 10;
const int switchSlidePin = 9;

int switchClawState = 0;
int switchLiftState = 0;
int switchSlideState = 0;
States state = Start;

const int angle_open_claw = 90;
const int angle_closed_claw = 0;

const int RailAcceleration = 15;//to change
const int RailMaxSpeed = 15;//to change
const int RailConstSpeed = 15;
const int SlidingAcceleration = 400;//to change
const int SlidingMaxSpeed = 1000;//to change
const int LiftingAcceleration = 200;
const int LiftingConstSpeed = 15;
const int LiftingMaxSpeed = 100;

const int SlideSwitchSideStep = 350; //TODO CHANGE MESURE THE ACTUAL NUMBER OF STEP FROM SWITCH SIDE
const int SlideNonSwitchSideStep = 750;//TODO CHANGE MESURE THE ACTUAL NUMBER OF STEP FROM NON SWITCH SIDE

bool containerDetected = false;   // used by lift_down and grab (and drop?)
const long MaxDownSteps = 2600; // Done


int nb_containers = 0;

long pos_x = 0;//?
long pos_y = 0;///?

// To stop if theres a problem with the motors
bool emergencyStop;

// To store all info on different tags we get
struct TagInfo {
  bool seen; // true if tag seen
  int  id; // ID
  int  side; // SwitchSide / NonSwitchSide
  long railPosSteps; // position absolue sur le rail
  int  deltaY; // dernier delta reçu
};


TagInfo tagsList[32];

// Two different state of side, whether its on the side of the switch or not
const int SwitchSide = 0;
const int NonSwitchSide = 1;

//Container and Cart id
const int YellowContainer = 0;
const int GreyContainer = 1;
const int Cart1 = 2;
const int Cart2 = 3;
const int CircuitStart = 4;
const int CircuitEnd = 5;
//Idle commands 

int deltaContainerCart = 0;

struct IdleCommand {
  int idContainer; // container name
  int idcargoDestination;
};
IdleCommand command = {0, 0};


bool targetmissing;

// ================== SETUP ==================


void setup() {
  Serial.begin(9600);
  delay(1000);
  Serial.println("Trail is starting");
  emergencyStop = false;
  state = Start;

  //pins switches
  pinMode(switchClawPin, INPUT); //TODO set up pull down resistors
  pinMode(switchSlidePin, INPUT);
  pinMode(switchLiftPin, INPUT);

  pinMode(switchClawPin, INPUT_PULLUP); //TODO set up pull down resistors
  pinMode(switchSlidePin, INPUT_PULLUP);
  pinMode(switchLiftPin, INPUT_PULLUP);

  pinMode(L_S, INPUT_PULLUP);
  pinMode(ENABLE_PIN, OUTPUT);

  clawServo.attach(servoPin);
  clawServo.write(angle_open_claw);

  Sliding.setMaxSpeed(SlidingMaxSpeed);
  Sliding.setAcceleration(SlidingAcceleration);

  Rail.setAcceleration(RailAcceleration);
  Rail.setMaxSpeed(RailMaxSpeed);

  Lifting.setAcceleration(LiftingAcceleration);
  Lifting.setMaxSpeed(LiftingMaxSpeed);



/*   //pins steppers //TODO check if we need more for setup
  pinMode(stepPinLift, OUTPUT);
  pinMode(dirPinLift, OUTPUT);
  pinMode(enablePinLift, OUTPUT);
 */

  //Stepper's speeds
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

  Serial.println("STOP");
}


// ================== STEP MM CONVERSION ==================


long mmToStepsRail(float mm) {
  // TODO: measure later (steps per mm on rail)
  const float STEPS_PER_MM_RAIL = 100.0f;
  return lround(mm * STEPS_PER_MM_RAIL);
}

long mmToStepsSlide(float mm) {
  // TODO: measure later (steps per mm on rail)
  const float STEPS_PER_MM_SLIDE = 100.0f;
  return lround(mm * STEPS_PER_MM_SLIDE);
}


// ================== MOVEMENT ==================


void close_open_claw(Claw_states desiredState){
  check_serial_for_alert();
  if(emergencyStop == true){
    return;
  }
  if(desiredState == Open){
    clawServo.write(55);
    delay(1000);
    Serial.println("Claw open !");
  }
  else if(desiredState == Close){
    clawServo.write(0);
    delay(1000);
    Serial.println("Claw closed !");
  }
  else{
    Serial.println("Error not a state");
  }
}

void lift_claw(Elevation_mecanism_direction direction, Elevation_state_up upState){ // To think about : Put position (enum) to elevate always to the same position and be able to move the claw properly

  if (direction == Down) {
    containerDetected = false;
    long startPos = Lifting.currentPosition();
    Lifting.setSpeed(-LiftingConstSpeed);

    while (digitalRead(switchClawPin) == HIGH ) {
      Lifting.runSpeed();
      if (labs(Lifting.currentPosition() - startPos) >= MaxDownSteps){
        containerDetected = false;
        Lifting.stop();
        Serial.println("Claw down without anything");
        return;
      }
      check_serial_for_alert();
        if(emergencyStop == true){
          Lifting.stop();
          return;
        }
    }
    containerDetected = true;
    Lifting.stop();
    Serial.println("Claw down with container !");
  } else if (direction == Up) {

    Lifting.setSpeed(-LiftingConstSpeed);
    if (upState == ToBeMoved) {

      Lifting.moveTo(0);
      while (Lifting.distanceToGo() != 0) {
        Lifting.run();
        check_serial_for_alert();
        if (emergencyStop) return;
      }
      Serial.println("Claw ready to be moved !");
      return;

    } else if (upState == ToTheTop) {
      while ( digitalRead(switchLiftPin) == HIGH) {
            Lifting.runSpeed();
            check_serial_for_alert();
            if (emergencyStop) return;
          }

      Lifting.stop();
      Serial.println("Claw stopped at max height");
    }
  }
}

void sliding_mecanism_movement(int delta_x){
  pos_x += delta_x;
  Sliding.moveTo(pos_x);
  while (Sliding.distanceToGo() != 0) {
    Sliding.run();
    check_serial_for_alert();
    if (emergencyStop == true){
        return;
    }
  }
}

void structure_movement_by(int delta_y){
  pos_y += delta_y;
  Rail.moveTo(pos_y);
  while (Rail.distanceToGo() != 0) {
    Rail.run();
    check_serial_for_alert();
    if(emergencyStop == true){
      return;
    }
  }
}

void structure_movement_to(int dest){
  pos_y = dest;
  Rail.moveTo(pos_y);
  while (Rail.distanceToGo() != 0) {
    Rail.run();
    check_serial_for_alert();
    if(emergencyStop == true){
      return;
    }
  }
}



// ================== CALIBRATION ==================

void initTags() {
  for (int i = 0; i < 32; i++) {
    tagsList[i].seen = false;
    tagsList[i].id = i;
    tagsList[i].side = 0;
    tagsList[i].deltaY = 0;
    tagsList[i].railPosSteps = 0;
  }
}


void calibration_for_tags(){
  Serial.println("ready");   // tell ESPCam to start
  initTags();

  Rail.setCurrentPosition(0);     // distance counter starts here
  pos_y = 0;

  bool moving = true;      // moving forward on the rail
  bool scanning = false;   // stopped, waiting for tag lines
  bool done = false;

  Rail.setAcceleration(0);         // runSpeed is easier for constant scan
  Rail.setSpeed(RailConstSpeed); 

  while (!done) {
    check_serial_for_alert();
    if (emergencyStop) return;

    if (moving) {
      Rail.runSpeed();
    }

    while (Serial.available()>0){
      String line = Serial.readStringUntil('\n');
      line.trim();

      if(line.equalsIgnoreCase("stop")){
        moving = false;
        scanning = true;

        Rail.setSpeed(0);
        Serial.println("Stopped for scanning");
        continue;
      }

      if (line.equalsIgnoreCase("continue")){
        moving = true;
        scanning = false;

        Rail.setSpeed(RailConstSpeed); 
        Serial.println("Continue moving");
        continue;
      }

      int id, side, dy;
      int parsed = sscanf(line.c_str(), "%d %d %d", &id, &side, &dy);

      if (parsed == 3 && id >= 0 && id < 32){
        tagsList[id].seen = true;
        tagsList[id].id = id;
        tagsList[id].side = side;
        tagsList[id].deltaY = dy;

        tagsList[id].railPosSteps = Rail.currentPosition() + dy;

        if (id == 5) {
          done = true;
          moving = false;
          scanning = false;
          Rail.setSpeed(0);
          Serial.println("End tag 5 reached. Calibration done.");
          break;
        }
      } else {
        Serial.print("Invalid line: ");
        Serial.println(line);
      }
    }
  }
}

void do_calibration(){

  while (digitalRead(switchSlidePin) == HIGH) {
    Sliding.run();
    check_serial_for_alert();
    if (emergencyStop) return;
  }
  Sliding.stop();
  Sliding.setCurrentPosition(0);
  pos_x = 0;

  lift_claw(Up,ToTheTop);
  if (emergencyStop) return;

  Lifting.stop();
  Lifting.setCurrentPosition(0);

  calibration_for_tags();
  Rail.setAcceleration(RailAcceleration);
}



// ================== IDLE STATE  ==================


void do_idle(){

  while (true) {
    while (!Serial.available()) {
      delay(5);
    }
    String line = Serial.readStringUntil('\n');
    line.trim();

    int c, dest;
    int parsed = sscanf(line.c_str(), "%d %d", &c, &dest);

    if (parsed != 2) {
      Serial.print("Invalid format (need 2 ints): ");
      Serial.println(line);
      continue;
    }

    bool firstIdIsContainer = (c == YellowContainer || c == GreyContainer);
    bool secondIdIsCart = (dest == Cart1 || dest == Cart2);

    if ( firstIdIsContainer && secondIdIsCart ){
      command.idContainer = c;
      command.idcargoDestination = dest;

      Serial.print("Valid command: container:");
      Serial.print(c);
      Serial.print("goes to cargo:");
      Serial.println(dest);
      break;

    } else {
      Serial.print("Invalid IDs: ");
      Serial.println(line);
      Serial.println("  container must be 0/1, cargos must be 2/3.");
    }
  }
  
}




// ================== GARB, DROP ==================


bool runUntilDone(AccelStepper &m) {
  while (m.distanceToGo() != 0) {
    m.run();
    check_serial_for_alert();
    if (emergencyStop) return false;
  }
  return true;
}

bool grab(int side) {
  
  if (emergencyStop) return false;  
  long target = (side == SwitchSide) ? SlideSwitchSideStep : SlideNonSwitchSideStep;
  sliding_mecanism_movement(target - pos_x);

  close_open_claw(Open);

  lift_claw(Down, ToBeMoved);

  if (!containerDetected) {
    lift_claw(Up, ToTheTop);
    return false;
  }

  delay(150); //To make sure its stable
  close_open_claw(Close);
  lift_claw(Up, ToTheTop);
  return true;
}


void drop(int side){
  if (emergencyStop) return false;  
  long target = (side == SwitchSide) ? SlideSwitchSideStep : SlideNonSwitchSideStep;
  sliding_mecanism_movement(target - pos_x);

  lift_claw(Down, ToBeMoved);
}



// ================== MAIN LOOP ==================


void loop() {
  switchClawState = digitalRead(switchClawPin);
  switchLiftState = digitalRead(switchLiftPin);
  switchSlideState = digitalRead(switchSlidePin);
  switch (state) {
    case Start:
      while(Serial.available() == 0) {

      }
      // blocking until ""
      state = Calibration;
      break;

    case Calibration:
       do_calibration();
       state = Idle;
      break;

    case Idle:
      do_idle();
      state = TravelToPosition;
      break;

    case TravelToPosition:
      int pos = tagsList[command.idContainer].railPosSteps;

      structure_movement_to(pos);
        state = Grab;
      break;

    case Grab: {
        int side = tagsList[command.idcargoPosition].side;
        bool ok = grab(side);
        state = ok ? TravelToDestination : Idle;
        break;
      }
    
    case TravelToDestination:
      int targetTag = command.idcargoDestination;
      int dest = tagsList[targetTag].deltaY;

      structure_movement_to(dest + deltaContainerCart);
      
      state = Drop;
      break;

    case Drop:
      int side = tagsList[command.idcargoDestination].side;
      drop(side);
      state = Idle;
      break;

    case Maintenance:
      break;
  }
^  
  

}
