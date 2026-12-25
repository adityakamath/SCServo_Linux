/**
 * @file HLSModes.cpp
 * @brief Self-checking test of every HLS operating mode on one free-running servo.
 *
 * WARNING: the servo spins freely through several turns. Remove every attachment.
 * Usage: ./HLSModes <port> [id=1] [baud=1000000] [--calibrate]
 * --calibrate also tests position calibration. It changes the position offset in
 * EEPROM and then writes the old value back.
 */
#include <cmath>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <unistd.h>
#include <scservo/SCServo.h>

static HLSCL servo;
static u8 id = 1;
static int failures = 0;
static volatile sig_atomic_t stop = 0;

static void check(bool ok, const char* what, double value)
{
	std::printf("%-4s %-52s %.1f\n", ok ? "PASS" : "FAIL", what, value);
	failures += !ok;
}

static void wait(double seconds) { if (!stop) usleep(static_cast<useconds_t>(seconds * 1e6)); }

// Measured speed from the position change, in steps/s (mode 0 limits 0/0 = multi-turn)
static double measure_steps_per_s(double seconds)
{
	const int before = servo.ReadPos(id);
	wait(seconds);
	return (servo.ReadPos(id) - before) / seconds;
}

static void rest()
{
	servo.EnableTorque(id, 0);
	wait(1.0);
}

static void test_position()
{
	servo.ServoMode(id);
	for (int target : {1024, 3072, 2048}) {
		servo.WritePosEx(id, target, 60, 50, 300);
		wait(2.0);
		const int pos = servo.ReadPos(id);
		check(std::abs(pos - target) <= 20, "mode 0: reaches the goal position (steps)", pos);
	}
	rest();
	int start = servo.ReadPos(id);
	servo.WritePosEx(id, 0, 60, 50, 0);
	wait(1.0);
	// A free shaft can settle by a few degrees; a driven one would move thousands of steps
	check(std::abs(servo.ReadPos(id) - start) <= 100, "mode 0: current limit 0 gives no motion (steps moved)",
		servo.ReadPos(id) - start);
	rest();
	// Hold where it is first, so the previous goal cannot move it
	start = servo.ReadPos(id);
	servo.WritePosEx(id, start, 60, 50, 300);
	wait(0.5);
	servo.WritePosEx(id, 0, 0, 50, 300);
	wait(1.0);
	check(std::abs(servo.ReadPos(id) - start) <= 20, "mode 0: speed 0 means stop (steps moved)",
		servo.ReadPos(id) - start);
	rest();
}

static void test_velocity()
{
	servo.WheelMode(id);
	for (int speed : {20, -20, 60}) {
		servo.WriteSpe(id, speed, 50, 300);
		wait(1.5);
		const double steps = measure_steps_per_s(1.0);
		check(std::fabs(steps - speed * 50.0) <= std::fabs(speed * 50.0) * 0.15,  // droops up to 11% at low speed
			"mode 1: speed unit is 50 steps/s (measured steps/s)", steps);
		double reported = 0;
		for (int i = 0; i < 40; ++i) { reported += servo.ReadSpeed(id) / 40.0; wait(0.05); }
		check(std::fabs(reported - speed) <= 4, "mode 1: present speed uses the same unit (mean)", reported);
	}
	servo.WriteSpe(id, 0, 50, 300);
	wait(1.0);
	check(std::fabs(measure_steps_per_s(0.5)) < 50, "mode 1: speed 0 stops (steps/s)", measure_steps_per_s(0.5));
	rest();
}

static void test_current()
{
	servo.EleMode(id);
	servo.EnableTorque(id, 1);
	for (int current : {40, -40}) {
		servo.WriteEle(id, current);
		wait(1.0);
		const double steps = measure_steps_per_s(0.5);
		check(current > 0 ? steps < -200 : steps > 200, "mode 2: positive current turns to lower positions (steps/s)", steps);
		std::printf("     mode 2: goal %d, present current %d (x6.5 mA)\n", current, servo.ReadCurrent(id));
		servo.WriteEle(id, 0);
		wait(1.0);
	}
	rest();
}

static void test_pwm()
{
	servo.PwmMode(id);
	servo.EnableTorque(id, 1);
	for (int pwm : {250, -250}) {
		servo.WritePwm(id, pwm);
		wait(1.0);
		const double steps = measure_steps_per_s(0.5);
		check(pwm > 0 ? steps < -200 : steps > 200, "mode 3: positive PWM turns to lower positions (steps/s)", steps);
	}
	servo.WritePwm(id, 0);
	rest();
}

static void test_damping_and_feedback()
{
	servo.ServoMode(id);
	check(servo.EnableTorque(id, 2) == 1 && servo.readByte(id, HLSCL_TORQUE_ENABLE) == 2,
		"torque switch 2 (damping) is accepted", servo.readByte(id, HLSCL_TORQUE_ENABLE));
	servo.EnableTorque(id, 0);
	check(servo.FeedBack(id) != -1, "bulk feedback read", 1);
	check(servo.ReadVoltage(-1) > 60, "voltage (0.1 V)", servo.ReadVoltage(-1));
	check(servo.ReadTemper(-1) > 0 && servo.ReadTemper(-1) < 70, "temperature (deg C)", servo.ReadTemper(-1));
	check(servo.readByte(id, 65) == 0, "servo status byte (no faults)", servo.readByte(id, 65));
}

static void write_offset(int raw)
{
	servo.unLockEprom(id);
	servo.writeWord(id, HLSCL_OFS_L, raw);
	servo.LockEprom(id);
}

static void test_calibration()
{
	rest();
	const int offset = servo.readWord(id, HLSCL_OFS_L);
	const int before = servo.ReadPos(id);
	check(servo.CalibrationOfs(id) == 1, "calibration command acknowledged", 1);
	wait(0.5);
	const int after = servo.ReadPos(id);
	check(std::abs(after - 2048) <= 20, "calibration: present position becomes 2048", after);
	std::printf("     position %d -> %d, offset register %d -> %d\n", before, after, offset,
		servo.readWord(id, HLSCL_OFS_L));
	write_offset(offset);
	wait(0.2);
	check(servo.readWord(id, HLSCL_OFS_L) == offset, "calibration: old offset restored", offset);
}

int main(int argc, char** argv)
{
	if (argc < 2) {
		std::printf("usage: %s <port> [id] [baud] [--calibrate]\n", argv[0]);
		return 2;
	}
	bool calibrate = false;
	int baud = 1000000;
	if (std::strcmp(argv[argc - 1], "--calibrate") == 0) { calibrate = true; --argc; }
	if (argc > 2) id = static_cast<u8>(std::atoi(argv[2]));
	if (argc > 3) baud = std::atoi(argv[3]);
	std::signal(SIGINT, [](int) { stop = 1; });
	std::signal(SIGTERM, [](int) { stop = 1; });
	if (!servo.begin(baud, argv[1]) || servo.Ping(id) == -1) {
		std::printf("No answer from servo %d on %s at %d baud\n", id, argv[1], baud);
		return 2;
	}
	// Modes 2 and 3 use register 44 as their output; put the current limit back afterwards
	const int current_limit = servo.readWord(id, HLSCL_GOAL_TORQUE_L);
	for (auto test : {test_position, test_velocity, test_current, test_pwm, test_damping_and_feedback}) {
		if (!stop) test();
	}
	if (calibrate && !stop) test_calibration();
	// Leave the servo safe: no motion, torque off, position mode
	servo.EnableTorque(id, 0);
	servo.ServoMode(id);
	servo.writeWord(id, HLSCL_GOAL_TORQUE_L, current_limit);
	servo.end();
	std::printf("%d failure(s)%s\n", failures, stop ? " (interrupted)" : "");
	return failures != 0 || stop;
}
