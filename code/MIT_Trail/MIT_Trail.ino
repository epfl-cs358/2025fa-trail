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

AccelStepper Rail(MotorInterfaceType, 31, 35, 33, 37);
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

enum Claw_states {
  Open,
  Close
};

enum Elevation_mecanism_direction {
  Up,
  Down
};

enum Elevation_state_up {
  ToBeMoved,
  ToTheTop,
  None  //For down direction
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

const int angle_open_claw = 20;
const int angle_closed_claw = 0;

const int RailAcceleration = 200;  //to change
const int RailMaxSpeed = 1000;     //to change
const int RailConstSpeed = -400;
const int SlidingAcceleration = 400;  //to change
const int SlidingMaxSpeed = 1000;     //to change
const int LiftingAcceleration = 200;
const int LiftingConstSpeed = 400;
const int LiftingMaxSpeed = 100;

const int SlideSwitchSideStep = 2000;      //TODO CHANGE MESURE THE ACTUAL NUMBER OF STEP FROM SWITCH SIDE
const int SlideNonSwitchSideStep = 18000;  //TODO CHANGE MESURE THE ACTUAL NUMBER OF STEP FROM NON SWITCH SIDE

const int threshold = 100;

bool containerDetected = false;  // used by lift_down and grab (and drop?)
const long MaxDownSteps = 2600;  // Done


int nb_containers = 0;

// To stop if theres a problem with the motors
bool emergencyStop;

// To store all info on different tags we get
struct TagInfo {
  bool seen;          // true if tag seen
  int id;             // ID
  char side;          // SwitchSide / NonSwitchSide (S/N)
  long railPosSteps;  // position absolue sur le rail
  long deltaY;        // dernier delta reçu
};

TagInfo tagsList[32];

// Two different state of side, whether its on the side of the switch or not
const char SwitchSide = 'S';
const char NonSwitchSide = 'N';

//Container and Cart id
const int GreyContainer = 0;
const int YellowContainer = 1;
const int Cart1 = 2;
const int Cart2 = 3;
const int CircuitStart = 4;
const int CircuitEnd = 5;
//Idle commands

int deltaContainerCart = 0;

struct IdleCommand {
  int idContainer;  // container name
  int idCargoDestination;
};
IdleCommand command = { 0, 0 };


bool targetmissing;

// ================== SETUP ==================


void setup() {
  Serial.begin(115200);
  Serial1.begin(115200);
  delay(1000);
  Serial.println("Trail is starting");
  emergencyStop = false;
  state = Start;

  //pins switches
  pinMode(switchClawPin, INPUT);  //TODO set up pull down resistors
  pinMode(switchSlidePin, INPUT);
  pinMode(switchLiftPin, INPUT);

  pinMode(switchClawPin, INPUT_PULLUP);  //TODO set up pull down resistors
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

  Serial.println("Mega ready");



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

// ================== GET UPDATED DELTA ESP32 =====================

long getDeltaFromESP32() {
  Serial1.print("Check pls");
  delay(1000);
  String reply = Serial1.readStringUntil("\n");
  reply.trim();
  long delta_check;
  int parsed = sscanf(reply.c_str(), "%ld", &delta_check);
  if (parsed != 1) {
    Serial.print("Invalid format (need 1 int): ");
    Serial.println(reply);
    return 0;
  } else {
    return delta_check;
  }
}
// ================== STEP MM CONVERSION ==================


long mmToStepsRail(float mm) {
  // TODO: measure later (steps per mm on rail)
  const float STEPS_PER_MM_RAIL = 10000.0f / 65.0f;
  return lroundf(mm * STEPS_PER_MM_RAIL);
}

long mmToStepsSlide(float mm) {
  // TODO: measure later (steps per mm on rail)
  const float STEPS_PER_MM_SLIDE = 100.0f;
  return lroundf(mm * STEPS_PER_MM_SLIDE);
}


// ================== MOVEMENT ==================


void close_open_claw(Claw_states desiredState) {
  check_serial_for_alert();
  if (emergencyStop == true) {
    return;
  }
  if (desiredState == Open) {
    clawServo.write(20);
    delay(1000);
    Serial.println("Claw open !");
  } else if (desiredState == Close) {
    clawServo.write(0);
    delay(1000);
    Serial.println("Claw closed !");
  } else {
    Serial.println("Error not a state");
  }
}

void lift_claw(Elevation_mecanism_direction direction, Elevation_state_up upState) {  // To think about : Put position (enum) to elevate always to the same position and be able to move the claw properly
  if (direction == Down) {
    containerDetected = false;
    long startPos = Lifting.currentPosition();
    Lifting.setSpeed(400);

    while (digitalRead(switchClawPin) == HIGH) {
      Lifting.runSpeed();
      if (labs(Lifting.currentPosition() - startPos) >= MaxDownSteps) {
        containerDetected = false;
        Lifting.stop();
        Serial.println("Claw down without anything");
        return;
      }
      check_serial_for_alert();
      if (emergencyStop == true) {
        Lifting.stop();
        return;
      }
    }
    containerDetected = true;
    Lifting.stop();
    Serial.println("Claw down with container !");
  } else if (direction == Up) {

    Lifting.setSpeed(-400);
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
      while (digitalRead(switchLiftPin) == HIGH) {
        Lifting.runSpeed();
        check_serial_for_alert();
        if (emergencyStop) return;
      }

      Lifting.stop();
      Serial.println("Claw stopped at max height");
    }
  }
}

void sliding_mecanism_movement(char side) {
  bool test = true;
  if (side == 'S') {
    Sliding.moveTo(SlideSwitchSideStep);
  } else if (side == 'N') {
    Sliding.moveTo(SlideNonSwitchSideStep);
  } else {
    Serial.println("Va bien te faire foutre");
    state = Maintenance;
    test = false;
  }
  while (Sliding.distanceToGo() != 0 && test) {
    Sliding.run();
    check_serial_for_alert();
    if (emergencyStop == true) {
      return;
    }
  }
}

void structure_movement_by(int delta_y) {
  Rail.moveTo(Rail.currentPosition() + delta_y);
  while (Rail.distanceToGo() != 0) {
    Rail.run();
    check_serial_for_alert();
    if (emergencyStop == true) {
      return;
    }
  }
}

void structure_movement_to(int dest) {
  Rail.moveTo(dest);
  while (Rail.distanceToGo() != 0) {
    Rail.run();
    check_serial_for_alert();
    if (emergencyStop == true) {
      return;
    }
  }
}



// ================== CALIBRATION ==================

void initTags() {
  for (int i = 0; i < 32; i++) {
    tagsList[i].seen = false;
    tagsList[i].id = i;
    tagsList[i].side = 'S';
    tagsList[i].deltaY = 0;
    tagsList[i].railPosSteps = 0;
  }
}


void calibration_for_tags() {
  Serial1.println("ready");  // tell ESPCam to start
  initTags();

  Rail.setCurrentPosition(0);  // distance counter starts here
  Serial.print("current position set to 0. Factually, current pos is :");
  Serial.println(Rail.currentPosition());

  bool moving = true;     // moving forward on the rail
  bool scanning = false;  // stopped, waiting for tag lines
  bool done = false;

  //Rail.setAcceleration(0);         // runSpeed is easier for constant scan
  Rail.setSpeed(RailConstSpeed);

  while (!done) {
    check_serial_for_alert();
    if (emergencyStop) return;

    if (moving) {
      Rail.runSpeed();
      Serial.print("Moving, current position in moving if statement");
      Serial.println(Rail.currentPosition());
    }

    while (Serial1.available() > 0) {
      String line = Serial1.readStringUntil('\n');
      line.trim();

      if (line.equalsIgnoreCase("stop")) {
        moving = false;
        scanning = true;

        Rail.setSpeed(0);
        Serial.println("Stopped for scanning");
        continue;
      }

      if (line.equalsIgnoreCase("continue")) {
        moving = true;
        scanning = false;

        Rail.setSpeed(RailConstSpeed);
        Serial.println("Continue moving");
        continue;
      }

      if (line.equalsIgnoreCase("idle")) {
        moving = false;
        scanning = false;
        done = true;

        Rail.setSpeed(0);
        Serial.println("Scanning done");
        continue;
      }


      int id, dy;
      char side;  // (S/N)
      int parsed = sscanf(line.c_str(), "%d %c %d", &id, &side, &dy);

      if (parsed == 3 && id >= 0 && id < 32) {
        tagsList[id].seen = true;
        tagsList[id].id = id;
        tagsList[id].side = side;  //(S/N)
        tagsList[id].deltaY = dy;

        tagsList[id].railPosSteps = Rail.currentPosition() + mmToStepsRail(dy);
        Serial.print("position to go with delta : ");
        Serial.println(tagsList[id].railPosSteps);
        Serial.print("current position on the rail : ");
        Serial.println(Rail.currentPosition());
        Serial.print("current position in terms of steps : ");
        Serial.println(mmToStepsRail(dy));

        Serial.println(line);

        /*if (id == 5) {
          done = true;
          moving = false;
          scanning = false;
          Rail.setSpeed(0);
          Serial.println("End tag 5 reached. Calibration done.");
          break;
        }*/
      } else {
        Serial.print("Invalid line: ");
        Serial.println(line);
      }
    }
  }
}


void do_calibration() {
  Sliding.setAcceleration(400);
  Sliding.setSpeed(-2000);
  Serial.println("Start sliding calibration");
  while (digitalRead(switchSlidePin) == HIGH) {
    Sliding.runSpeed();
    check_serial_for_alert();
    if (emergencyStop) return;
  }
  Sliding.stop();
  Sliding.setCurrentPosition(0);
  Serial.println("Sliding calibrated");

  Serial.println("Start lift calibration");
  lift_claw(Up, ToTheTop);
  if (emergencyStop) return;

  Lifting.stop();
  Lifting.setCurrentPosition(0);
  Lifting.moveTo(500);
  while (Lifting.distanceToGo() != 0) {
    Lifting.run();
  }
  Lifting.setCurrentPosition(0);
  Serial.println("lift calibrated");

  Serial.println("Start Rail calibration");
  calibration_for_tags();
  Rail.setAcceleration(RailAcceleration);

  Serial.println("END Rail calibration");

  Serial.println("OPEN CLAW");
  close_open_claw(Open);
}



// ================== IDLE STATE  ==================


void do_idle() {

  while (true) {
    while (Serial1.available() == 0) {}
    String line = Serial1.readStringUntil('\n');
    line.trim();

    int container, dest;
    int parsed = sscanf(line.c_str(), "%d %d", &container, &dest);

    if (parsed != 2) {
      Serial.print("Invalid format (need 2 ints): ");
      Serial.println(line);
      continue;
    }

    bool firstIdIsContainer = (container == YellowContainer || container == GreyContainer);
    bool secondIdIsCart = (dest == Cart1 || dest == Cart2);

    if (firstIdIsContainer && secondIdIsCart) {
      command.idContainer = container;
      command.idCargoDestination = dest;

      Serial.print("Valid command: container: ");
      Serial.print(container);
      Serial.print(" goes to cargo: ");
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

bool grab(char side) {

  if (emergencyStop) return false;
  sliding_mecanism_movement('S');
  //demander value pour check if isok
  long delta_esp = getDeltaFromESP32();
  if (abs(delta_esp) > threshold) {
    structure_movement_by(mmToStepsRail(delta_esp));
    Serial.println("adjustement made");
  }
  sliding_mecanism_movement(side);

  close_open_claw(Open);

  lift_claw(Down, None);

  if (!containerDetected) {
    lift_claw(Up, ToTheTop);
    return false;
  }

  delay(150);  //To make sure its stable
  close_open_claw(Close);
  lift_claw(Up, ToBeMoved);
  return true;
}


void drop(char side) {
  if (emergencyStop) return false;
  sliding_mecanism_movement(side);

  lift_claw(Down, None);

  close_open_claw(Open);
  lift_claw(Up, ToBeMoved);
}

// ================== MAIN LOOP ==================


void loop() {
  switchClawState = digitalRead(switchClawPin);
  switchLiftState = digitalRead(switchLiftPin);
  switchSlideState = digitalRead(switchSlidePin);
  switch (state) {
    case Start:
      {
        Serial.println("State : Start");
        while (Serial1.available() == 0) {}  // wait info from esp32 (nb kart and container)
        String reply;
        do {
          reply = Serial1.readStringUntil('\n');
          reply.trim();
          if (reply.length() > 0) {
            Serial.print("From ESP32: ");
            Serial.println(reply);
          }
        } while (!reply.equalsIgnoreCase("Connected"));
        //Serial1.println("Acknoledge connection");
        Serial.println("State will go on Calibration");
        state = Calibration;
        break;
      }

    case Calibration:
      {
        Serial.println("State : Calibration");
        do_calibration();
        state = Idle;
        break;
      }

    case Idle:
      {
        Serial.println("State : Idle");
        do_idle();
        state = TravelToPosition;
        break;
      }

    case TravelToPosition:
      {
        Serial.println("State : TravelToPosition");
        long position_custom = tagsList[command.idContainer].railPosSteps;
        //pos =
        Serial.println(position_custom);
        structure_movement_to(position_custom);
        state = Grab;
        break;
      }

    case Grab:
      {
        Serial.println("State : Grab");
        char side = tagsList[command.idContainer].side;
        Serial.print("side : ");
        Serial.println(side);
        bool ok = grab(side);
        state = ok ? TravelToDestination : Idle;
        break;
      }

    case TravelToDestination:
      {
        Serial.println("State : TravelToDestination");
        int targetTag = command.idCargoDestination;
        long dest = tagsList[targetTag].railPosSteps;

        structure_movement_to(dest);
        Serial.println(dest);
        state = Drop;
        break;
      }

    case Drop:
      {
        Serial.println("State : Drop");
        char side = tagsList[command.idCargoDestination].side;
        drop(side);
        state = Idle;
        break;
      }

    case Maintenance:
      {
        Serial.println("State : Maintenance");
        break;
      }
  }
}
