#include "main.h"
#include "api.h"
#include <cmath>
#include "lemlib/api.hpp" // IWYU pragma: keep

using namespace std;
using namespace pros;
using namespace competition;

Controller master(pros::E_CONTROLLER_MASTER);
MotorGroup rightMG({-1, -2}, pros::MotorGearset::blue, pros::MotorEncoderUnits::degrees);   // Creates a motor group with reversed ports 1 & 2
MotorGroup leftMG({18, 19}, pros::MotorGearset::blue, pros::MotorEncoderUnits::degrees);  // Creates a motor group with forwards port 18 & 19

Motor inOutMotor({-17}); // Creates a motor with port 17 to handle intake/extake
Motor cascadeLiftMotor({-16}); // Creates a motor with reversed port 16 to handle the cascade lift. 
Motor clawMotor({10});  // Creates a motor with port 10 to handle the claw
Motor clawRotationMotor({-9}); // Creates a motor with reversed port 9 to handle the claw

Rotation clawRotationSensor(8); // Creates a rotation sensor with port 8 to find the claw's angle


// CONSTANT VARIABLE DECLARATIONS
const int maxVel = 600; // Defines the max velocity that the motors can use
const int midPosition = 319; // Degree value that determines the specific angle to reach the middle position preset on the claw
const int highPosition = 341; // Degree value that determines the specific angle to reach the top position preset on the claw
const int lowPosition = 235; // Degree value that determines the specific angle to reach the bottom position preset on the claw


/**
 * A callback function for LLEMU's center button.
 *
 * When this callback is fired, it will toggle line 2 of the LCD text between
 * "I was pressed!" and nothing.
 */
/*
void on_center_button() {
	static bool pressed = false;
	pressed = !pressed;
	if (pressed) {
		pros::lcd::set_text(2, "I was pressed!");
	} else {
		pros::lcd::clear_line(2);
	}
}
*/
/**
 * Runs initialization code. This occurs as soon as the program is started.
 *
 * All other competition modes are blocked by initialize; it is recommended
 * to keep execution time for this mode under a few seconds.
 */
void initialize() {
	pros::lcd::initialize();
	pros::lcd::set_text(1, "Hello PROS User!");	

	pros::lcd::set_text(7, "         Auton 1      Auton 2     Auton 3");

	pros::lcd::register_btn0_cb([] { pros::lcd::set_text(3, "Left Button Pressed"); }); // Lambdas to handle left button press
	pros::lcd::register_btn1_cb([] { pros::lcd::set_text(3, "Center Button Pressed"); }); // Lambdas to handle center button press
	pros::lcd::register_btn2_cb([] { pros::lcd::set_text(3, "Right Button Pressed"); }); // Lambdas to handle right button press

}

/**
 * Runs while the robot is in the disabled state of Field Management System or
 * the VEX Competition Switch, following either autonomous or opcontrol. When
 * the robot is enabled, this task will exit.
 */
void disabled() {}

/**
 * Runs after initialize(), and before autonomous when connected to the Field
 * Management System or the VEX Competition Switch. This is intended for
 * competition-specific initialization routines, such as an autonomous selector
 * on the LCD.
 *
 * This task will exit when the robot is enabled and autonomous or opcontrol
 * starts.
 */
void competition_initialize() {}


/*Contains the autonomous movements in a switch case such as:
  moving forward, turning both directions, slowing down, or other autonomous 
  movements that we may need/want

  1 - Forward
  2 - Backward
  3 - Turn 45 degrees to the right
  4 - Turn 90 degrees to the right
  Def - Stop
*/
void passiveMove(int dir){
	switch(dir){
		//A forward movement at a slow speed
		case 1:
			rightMG.move_velocity(maxVel/6);
			leftMG.move_velocity(maxVel/6);
			break;

		//B backward movement at a slow speed
		case 2:
			rightMG.move_velocity(-maxVel/6);
			leftMG.move_velocity(-maxVel/6);
			break;

		//C turns the bot 45 degrees to the right at a slow speed
		case 3: 
			rightMG.move_relative(-335, maxVel/6);
			leftMG.move_relative(335, maxVel/6);
			break;

		//D turns the bot 90 degrees to the right at a slow speed
		case 4:
			rightMG.move_relative(-670, maxVel/6);
			leftMG.move_relative(670, maxVel/6);
			break;

		//Stopping the velocity entirely
		default:
			rightMG.move_velocity(0);
			leftMG.move_velocity(0);
			break;
	}
}

//Contains the primary control scheme (arcade style) for driver control to be used as a
//task in the opcontrol method
void twoStick(){
	while (true) {
		// Arcade control scheme
		double leftStick = -master.get_analog(E_CONTROLLER_ANALOG_LEFT_Y);    // Gets amount forward/backward from left joystick
		double rightStick = master.get_analog(E_CONTROLLER_ANALOG_RIGHT_X);  // Gets the turn left/right from right joystick
		leftMG.move_voltage((leftStick - rightStick) * 94.48818898);                      // Sets left motor voltage
		rightMG.move_voltage((leftStick + rightStick) * 94.48818898);                     // Sets right motor voltage
		pros::delay(20);                               // Run for 20 ms then update
	}
}

// Function that handles intake/extake
// Adds optional paramaters to handle whether this funciton is being called autonomously
void inOut(int auton = 2) { 
	if (auton == 2) { // If auton equals 2, then this function is being called as a task from pros, which means it needs manual controls
		while (true) {
			if (master.get_digital(E_CONTROLLER_DIGITAL_R2)) { // Intakes while holding R2 
				inOutMotor.move_velocity(maxVel); // Sets the forward velocity
			
			} else if (master.get_digital(E_CONTROLLER_DIGITAL_R1)) { // Extakes while holding R1
				inOutMotor.move_velocity(-(maxVel)); // Sets the backwards velocity

			} else { // If neither buttons are being pressed
				inOutMotor.move_velocity(0); // Stops the motor
			}
			pros::delay(20);
			
		}

	} else {
		// Not equaling 2 means this function is being manually called for autonomous, and the auton value provided will decide how the lift moves
		if (auton == 1) { // Auton equaling 1 means the intake system needs to intake
			inOutMotor.move_velocity(maxVel); // Sets the intake motor's velocity to cause it to intake

		} else if (auton == 0) { // Auton equaling 0 means the intake system needs to stop
			inOutMotor.move_velocity(0); // Sets the intake motor's velocity to 0 to make it stop

		} else if (auton == -1) { // Auton equaling -1 means the intake system needs to extake
			inOutMotor.move_velocity(-maxVel); // Sets the intake motor's reversed velocity to cause it to extake
		}
	}
}

// Function to handle the raising and lowering of the cascade lift
// Adds optional paramaters to handle whether this funciton is being called autonomously
void cascadeLift(int auton = 2) {
	if (auton == 2) { // If auton equals 2, then this function is being called as a task from pros, which means it needs manual controls
		while (true) {
			if (master.get_digital(E_CONTROLLER_DIGITAL_X)) { // Moves cascade lift up when holding the x button
				cascadeLiftMotor.move_velocity(maxVel); // Sets velocity of the cascade lift to go up

			} else if (master.get_digital(E_CONTROLLER_DIGITAL_B)) { // Moves cascade lift down when holding the b button
				cascadeLiftMotor.move_velocity(-(maxVel)); // Sets velocity of the cascade lift to go down

			} else {
				cascadeLiftMotor.move_velocity(0); // Stops the motor
			}
			pros::delay(20);
		}

	} else { 
		// Not equaling 2 means this function is being manually called for autonomous, and the auton value provided will decide how the lift moves
		if (auton == 1) { // 1 Will cause the cascade to go up, or forward
			cascadeLiftMotor.move_velocity(maxVel); // Sets the cascade lift motor's velocity

		} else if (auton == 0) { // 0 Will cause the cascade motor to stop
			cascadeLiftMotor.move_velocity(0); // Stops the cascade lift motor

		} else if (auton == -1) { // -1 Will cause the cascade to go down, or backward
			cascadeLiftMotor.move_velocity(-maxVel); // Sets the cascade lift motor's reversed velocity
		}
	}
}

// Function to handle the claw
// Adds optional paramaters to handle whether this funciton is being called autonomously
void claw(int auton = 2) {
	if (auton == 2) { // If auton equals 2, then this function is being called as a task from pros, which means it needs manual controls
		while (true) {
			if (master.get_digital(E_CONTROLLER_DIGITAL_L2)) { // If button L2 is being held down
				clawMotor.move_velocity(maxVel / 3); // Set forward velocity for the claw motor

			} else if (master.get_digital(E_CONTROLLER_DIGITAL_L1)) { // If button L1 is being held down
				clawMotor.move_velocity(-(maxVel / 3)); // Set backwards velocity for the claw motor

			} else { // If neither button is being held down
				clawMotor.move_velocity(0); // Stops the motor
			}
			
			pros::delay(20);
		}
	} else {
		// Not equaling 2 means this function is being manually called for autonomous, and the auton value provided will decide how the claw moves
		if (auton == 1) { // 1 Will cause the claw to intake
			clawMotor.move_velocity(maxVel / 3); // Sets the claw motor's velocity to make it intake

		} else if (auton == 0) { // 0 Will cause the claw motor to stop
			clawMotor.move_velocity(0); // Stops the claw motor

		} else if (auton == -1) { // -1 Will cause the claw to extake
			clawMotor.move_velocity(-maxVel / 3); // Sets the claw motor's velocity to make it extake
		}
	} 
}

// Legacy function to handle the rotation of the claw if the rotation sensor version breaks
void clawRotationLegacy() {
	/* USE THIS IF WE WANT MANUAL CLAW ROTATION
	
	while (true) {
		if (master.get_digital(E_CONTROLLER_DIGITAL_UP)) { // If d-pad button up is being pressed
			clawRotationMotor.move_velocity(maxVel / 15); // Sets forward velocity for the claw rotation motor

		} else if (master.get_digital(E_CONTROLLER_DIGITAL_DOWN)) { // If d-pad button down is being pressed
			clawRotationMotor.move_velocity(-(maxVel / 15)); // Sets backwards velocity for the claw rotation motor

		} else { // If neither button is being held down
			clawRotationMotor.move_velocity(0); // Stops the claw rotation motor
		}

		pros::delay(20);
	 } */

	
	// CLAW ROTATIOIN WITH PRESETS
	bool clawUp = true; // Boolean checker to make sure you can't go up when already up, and down when already down

	while (true) {
		if (master.get_digital(E_CONTROLLER_DIGITAL_UP) && !clawUp) { // If d-pad button up gets pressed and the claw is not up
			clawRotationMotor.move_velocity(maxVel / 13); // Sets the speed of the claw rotation motor to make it go up
			pros::delay(500); // Runs for 500 ms
			clawRotationMotor.move_velocity(0); // Stops the claw rotation motor

			clawUp = true; // Changes the boolean value to true so you can't go up again

		} else if (master.get_digital(E_CONTROLLER_DIGITAL_DOWN) && clawUp) { // If d-pad button down gets pressed and the claw is currently up
			clawRotationMotor.move_velocity(-(maxVel / 15)); // Sets the speed of the claw rotation motor to make it go down

			clawUp = false; // Changes the boolean value to false so you can't go down again
		} else if (master.get_digital(E_CONTROLLER_DIGITAL_A)) { // Third preset to make claw reach the toggle 
			clawRotationMotor.move_velocity(-(maxVel / 6)); // Moves claw all the way down to confirm it's location
			pros::delay(150); // Runs for 150 ms

			clawRotationMotor.move_velocity(maxVel / 10); // Moves claw back up to reach the toggle
			pros::delay(600); // Runs for 700 ms

			clawRotationMotor.move_velocity(0);

		}
		pros::delay(20);
	}

}

// Helper function to get the claw's angle in a rounded, whole number 
int getClawDegrees() {
	std::int32_t rawDegrees = clawRotationSensor.get_angle(); // Gets the raw angle as centidegrees
	double degrees = rawDegrees / 100.0; // Turns the centidegrees into actual degrees
	return static_cast<int>(std::round(degrees)); // Rounds the degrees to a whole number and casts it to an integer
}

// Helper funtion that moves the claw to a specific angle
void moveClawToAngle(int angle, int initizalizingSpeed = 2) {
	int currentDegrees = getClawDegrees(); // Gets the current angle

	int elapsed = 0; // Creates a base value to calculate the elapsed time 
	int speed = initizalizingSpeed; // Speed value that will be divided by maxVel, higher speed will mean a slower claw rotation
	// Speed starts with the intizialing Speed paramter so the claw can start slower if needed

	// Creates two if statements that effectively check if the currentDegrees is in the angle range +- 2
	if (currentDegrees < angle - 2) { // If the current angle is lower then the target - 2 then it needs to go down
		while (getClawDegrees() < angle - 2) { // Loops and waits 5 ms each turn until the claw reaches or is greater than the angle
			pros::delay(5);
			
			clawRotationMotor.move_velocity(-(maxVel / speed)); // Sets the motor's velocity to make the claw go down
			elapsed += 5; // Increases elapsed time by 5 ms
			speed = initizalizingSpeed + (elapsed / 500); // Adds 1 to speed for every 500 ms of elapsed timeS

		}

		clawRotationMotor.move_velocity(0); // Stops the motor

	} else if (currentDegrees > angle + 2) { // If the current angle is lower then the target + 2 then it needs to go up
		while (getClawDegrees() > angle + 2) { // Loops and waits 5 ms each turn until the claw reaches or is less than the angle
			pros::delay(5);
			
			clawRotationMotor.move_velocity(maxVel / speed); // Sets the motor's velocity to make the claw go up
			elapsed += 5; // Increases elapsed time by 5 ms
			speed = initizalizingSpeed + (elapsed / 500); // Adds 1 to speed for every 500 ms of elapsed times
		}

		clawRotationMotor.move_velocity(0); // Stops the motor

	} // If those two are false, then the claw is already at or around the specified angle, so it does nothing
}

// More efficient function to handle the rotation of the claw by using a rotation sensor
void clawRotation() {
	moveClawToAngle(midPosition); // Makes claw start at mid position

	int maintainAngle = midPosition; // Variable to make the claw maintain its location, starts at mid position since the claw will start at the mid position

	while (true) {
		int currentDegrees = getClawDegrees(); // Gets the claw's current angle
		pros::lcd::print(1, "Current Degrees: %d", currentDegrees);

		if (master.get_digital(E_CONTROLLER_DIGITAL_UP)) { // Checks if the up arrow on the d-pad is being pressed
			// Causes the claw to go up

			if (currentDegrees <= midPosition + 5 && currentDegrees >= midPosition - 5) { // Checks if the current position of the claw is at the mid position
				moveClawToAngle(highPosition);
				maintainAngle = highPosition; // Changes the maintain position to the high position

			} else if (currentDegrees <= highPosition + 5 && currentDegrees >= highPosition - 5) {// Checks if the claw is at the high position
				// Does nothing so you can't go up when you are already at the max height

			} else if (currentDegrees <= lowPosition + 5 && currentDegrees >= lowPosition - 5) { // Claw is at the bottom
				moveClawToAngle(midPosition);
				maintainAngle = midPosition; // Changes the maintain position to the mid position
				
			} else { // The claw is at an unkown angle
				pros::lcd::print(3, "ERROR: Claw isn't at any position; Making it go to the mid position to reset"); // Sends a debug message
				moveClawToAngle(midPosition); // Makes the claw go to the mid position
				maintainAngle = midPosition; // Adjusts the maintain angle to the mid position
			}

		} else if (master.get_digital(E_CONTROLLER_DIGITAL_DOWN)) { // Checks if the bottom arrow on the d-pad is being pressed
			// Causes the claw to go down

			if (currentDegrees <= midPosition + 10 && currentDegrees >= midPosition - 10) { // Checks if the current position of the claw is at the mid position
				moveClawToAngle(lowPosition); // Makes the claw go to the bottom position
				maintainAngle = lowPosition;  // Changes the maintain position to the bottom position
				

			} else if (currentDegrees <= highPosition + 5 && currentDegrees >= highPosition - 5) { // Checks if the claw is at the high position
				moveClawToAngle(midPosition);
				maintainAngle = midPosition; // Changes the maintain position to the mid position

			} else  if (currentDegrees <= lowPosition + 5 && currentDegrees >= lowPosition - 5) { // Claw is at the bottom
				// Does nothing so you can't go lower when you are already at the lowest
			
			} else { // The Claw is at an unkown angle
				pros::lcd::print(3, "ERROR: Claw isn't at any position; Making it go to the mid position to reset"); // Sends a debug message
				moveClawToAngle(midPosition); // Makes the claw go to the mid position
				maintainAngle = midPosition; // Adjusts the maintain angle to the mid position
			}
		} else { // Nothing pressed, maintain position
			moveClawToAngle(maintainAngle, 10); // Calls claw to angle but starts with a slow speed to not make the claw jerk around
			
		}

		pros::lcd::print(1, "Current Degrees: %d", currentDegrees);	// Prints the claw's current angle for debugging
		// pros::lcd::print(2, "Current Claw Rotation Motor Temperature: %lf C", clawRotationMotor.get_temperature()); Use this if needed to check when the motor overheats
		pros::delay(20);
	}
}

/**
 * Runs the user autonomous code. This function will be started in its own task
 * with the default priority and stack size whenever the robot is enabled via
 * the Field Management System or the VEX Competition Switch in the autonomous
 * mode. Alternatively, this function may be called in initialize or opcontrol
 * for non-competition testing purposes.
 *
 * If the robot is disabled or communications is lost, the autonomous task
 * will be stopped. Re-enabling the robot will restart the task, not re-start it
 * from where it left off.
 */

void autonomous() {
	pros::lcd::print(4, "Auton started");
	// Autonomous code to test that the different functions work
	
	cascadeLift(1);
	pros::delay(1500);
	cascadeLift(0);
	moveClawToAngle(highPosition);
	moveClawToAngle(highPosition);
	claw(1);
	pros::delay(1500);
	moveClawToAngle(midPosition);
	moveClawToAngle(midPosition);
	

	claw(0);
	passiveMove(4);
	pros::delay(250);
	passiveMove(4);
	pros::delay(250);

	


}

/**
 * Runs the operator control code. This function will be started in its own task
 * with the default priority and stack size whenever the robot is enabled via
 * the Field Management System or the VEX Competition Switch in the operator
 * control mode.
 *
 * If no competition control is connected, this function will run immediately
 * following initialize().
 *
 * If the robot is disabled or communications is lost, the
 * operator control task will be stopped. Re-enabling the robot will restart the
 * task, not resume it from where it left off.
 */
void opcontrol() {
	Task movement(twoStick);

	// Uses lambdas from now on to make pros::Task work without needing an empty paramater functions
	// This allows for the same functions to be used for autonomous and manual control
	Task intakeExtake([] { inOut(); });
	Task cascadeHandling([] { cascadeLift(); }); 
	Task clawHandling([] { claw(); });
	Task clawRotationHandling([] { clawRotation(); });
}
