/**
 * @file SyncWriteSpeed.cpp
 * @brief Velocity sweep of all servos in one packet, with a measured range summary
 *
 * HLS version of sandbox/sts_examples/SyncWriteSpeed. Servo ID 1 at 1000000 baud. For more servos, add IDs and one value per servo in each array.
 * Speed unit: 50 steps/s (0 stops). Current limit unit: 6.5 mA (0 gives no motion).
 * WARNING: the shafts move. Keep them free. Press Ctrl+C to stop.
 *
 * Usage: ./SyncWriteSpeed /dev/ttyUSB0
 */
#include <iostream>
#include <iomanip>
#include <csignal>
#include <cmath>
#include <unistd.h>
#include <vector>
#include <scservo/SCServo.h>
#include <scservo/INST.h>

HLSCL hlscl;

const int N = 1;  // number of servos

u16 Torque_array[N] = {300};

void safeShutdown() {
    u8 ids[N] = {1};
    s16 Speed_array[N] = {0};
    u8 Acc_array[N] = {254};
    hlscl.SyncWriteSpe(ids, N, Speed_array, Acc_array, Torque_array);
    usleep(500000);
    for(int i=0; i<N; i++) {
        hlscl.EnableTorque(ids[i], 0);
    }
    hlscl.end();
    std::cout << "Motors stopped and torque disabled." << std::endl;
}

u8 ID[N] = {1};
int speed_offsets[N] = {0};
int min_speeds[N] = {0};
int max_speeds[N] = {0};

void signalHandler(int signum) {
    if (signum == SIGINT) {
        safeShutdown();
        std::cout<<"Terminated by user (SIGINT)"<<std::endl;
        exit(0);
    }
}

int measureSpeed(u8 motor_id, int samples=5) {
    int total = 0;
    for(int i=0; i<samples; i++) {
        hlscl.FeedBack(motor_id);
        int speed = hlscl.ReadSpeed(-1);
        total += speed;
        usleep(50000);
    }
    return total / samples;
}

const int NEGATIVE_BUFFER_START = -48;
const int NEGATIVE_BUFFER_END = -52;
const int POSITIVE_BUFFER_START = 48;
const int POSITIVE_BUFFER_END = 52;

void smoothRampToValue(u8* ids, int num_motors, int target, int step = 4, int delay_us = 100000) {
    int current = 0;
    s16 Speed_array[N] = {0};
    u8 Acc_array[N] = {254};
    if (target < 0) {
        for(; current >= target; current -= step) {
            for(int i=0; i<num_motors; i++) Speed_array[i] = current;
            hlscl.SyncWriteSpe(ids, num_motors, Speed_array, Acc_array, Torque_array);
            usleep(delay_us);
        }
    } else {
        for(; current <= target; current += step) {
            for(int i=0; i<num_motors; i++) Speed_array[i] = current;
            hlscl.SyncWriteSpe(ids, num_motors, Speed_array, Acc_array, Torque_array);
            usleep(delay_us);
        }
    }
    for(int i=0; i<num_motors; i++) Speed_array[i] = target;
    hlscl.SyncWriteSpe(ids, num_motors, Speed_array, Acc_array, Torque_array);
    usleep(200000);
}

void smoothStopMotors(u8* ids, int num_motors) {
    smoothRampToValue(ids, num_motors, 0, 4, 100000);
}

void testAllMotors(int test_speed=20) {
    const int min_cmd = -48;
    const int max_cmd = 48;
    const int step = 2;
    const int sweep_delay_us = 62500;

    std::vector<int> measured_speeds[N];

    std::cout << "== Ramping down 0 to " << min_cmd << " ==" << std::endl;
    smoothRampToValue(ID, N, -48, 4, 250000);
        
    std::cout << "== Start sweep: " << min_cmd << " to " << max_cmd << " ==\n" << std::endl;
    for(int cmd = min_cmd; cmd <= max_cmd; cmd += step) {
        s16 Speed_array[N] = {cmd};
        u8 Acc_array[N] = {254};
        hlscl.SyncWriteSpe(ID, N, Speed_array, Acc_array, Torque_array);
        usleep(500000);
        int speeds[N];
        for(int i=0; i<N; i++) {
            hlscl.FeedBack(ID[i]);
            speeds[i] = hlscl.ReadSpeed(ID[i]);
            measured_speeds[i].push_back(speeds[i]);
        }
        std::cout << "\rCMD: " << std::setw(5) << cmd;
        for(int i=0; i<N; i++) std::cout << " | M" << (int)ID[i] << ": " << std::setw(5) << speeds[i];
        std::cout << std::flush;
    }
    std::cout << std::endl << "\n== Sweep complete ==" << std::endl;

    std::cout << "== Ramping down " << max_cmd << " to 0 ==\n" << std::endl;
    smoothRampToValue(ID, N, 0, 4, 250000);

    std::cout << "\n=== SUMMARY ===" << std::endl;
    std::cout << "Input command range: " << min_cmd << " to " << max_cmd << std::endl;
    for(int i=0; i<N; i++) {
        if (measured_speeds[i].empty()) {
            std::cout << "Motor ID " << (int)ID[i] << ": No measured speeds." << std::endl;
            continue;
        }
        int min_measured = measured_speeds[i][0];
        int max_measured_val = measured_speeds[i][0];
        for (size_t j = 1; j < measured_speeds[i].size(); ++j) {
            if (measured_speeds[i][j] < min_measured) min_measured = measured_speeds[i][j];
            if (measured_speeds[i][j] > max_measured_val) max_measured_val = measured_speeds[i][j];
        }
        int midpoint_offset = (max_measured_val + min_measured) / 2;
        std::cout << "\nMotor ID " << (int)ID[i] << ":" << std::endl;
        std::cout << "  Measured speed range: " << min_measured << " to " << max_measured_val << std::endl;
        std::cout << "  Midpoint offset: " << midpoint_offset << std::endl;
    }
    s16 Speed_array2[N] = {0};
    u8 Acc_array2[N] = {254};
    hlscl.SyncWriteSpe(ID, N, Speed_array2, Acc_array2, Torque_array);
    sleep(1);
}

int main(int argc, char **argv)
{
    if(argc<2){
        std::cout<<"argc error! Usage: ./SyncWriteSpeed /dev/ttySERVO"<<std::endl;
        return 0;
    }
    
    std::cout<<"serial:"<<argv[1]<<std::endl;
    if(!hlscl.begin(1000000, argv[1])){
        std::cout<<"Failed to init hls motor!"<<std::endl;
        return 0;
    }

    signal(SIGINT, signalHandler);
    
    std::cout << "Initializing motors..." << std::endl;
    for(size_t i=0; i<sizeof(ID)/sizeof(ID[0]); i++){
        int init_ret = hlscl.InitMotor(ID[i], 1, 1);
        std::cout << "Initialize motor " << (int)ID[i] << " in velocity mode (ret=" << init_ret << ")" << std::endl;
        usleep(100000);
    }
    usleep(500000);
    
    std::cout << "\n=== TEST ===" << std::endl;
    try {
        testAllMotors(20);
        std::cout << "\nStopping all motors..." << std::endl;
        safeShutdown();
        std::cout << "Exiting..." << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "ERROR: " << e.what() << std::endl;
        safeShutdown();
        return 1;
    } catch (...) {
        std::cerr << "Unknown error occurred." << std::endl;
        safeShutdown();
        return 2;
    }
}
