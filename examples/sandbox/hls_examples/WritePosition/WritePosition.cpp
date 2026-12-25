/**
 * @file WritePosition.cpp
 * @brief Position control, one servo at a time
 *
 * HLS version of sandbox/sts_examples/WritePosition. Servo IDs 7, 8, 9 at 1000000 baud.
 * Speed unit: 50 steps/s (0 stops). Current limit unit: 6.5 mA (0 gives no motion).
 * WARNING: the shafts move. Keep them free. Press Ctrl+C to stop. Calibration changes the stored zero.
 *
 * Usage: ./WritePosition /dev/ttyUSB0
 */
#include <iostream>
#include <csignal>
#include <scservo/SCServo.h>

HLSCL hlscl;

u8 ID[3] = {7, 8, 9};
s16 P0 = 2048;
s16 P1 = 4095;
u16 V = 48;
u16 T = 300;
u8 A = 50;

void signalHandler(int signum) {
    if (signum == SIGINT) {
        for(size_t i=0; i<sizeof(ID)/sizeof(ID[0]); i++){
            hlscl.EnableTorque(ID[i], 0);
        }
        hlscl.end();
        std::cout<<"Terminated + Torque Disabled"<<std::endl;
        exit(0);
    }
}

int main(int argc, char **argv)
{
    if(argc<2){
        std::cout<<"argc error!"<<std::endl;
        return 0;
    }
    
    std::cout<<"serial:"<<argv[1]<<std::endl;
    if(!hlscl.begin(1000000, argv[1])){
        std::cout<<"Failed to init hls motor!"<<std::endl;
        return 0;
    }

    signal(SIGINT, signalHandler);

    for(size_t i=0; i<sizeof(ID)/sizeof(ID[0]); i++){
        int init_ret = hlscl.InitMotor(ID[i], 0, 1);
        std::cout << "Initialize motor " << (int)ID[i] << " in position mode (ret=" << init_ret << ")" << std::endl;
        usleep(100000);
        int acc_ret = hlscl.writeByte(ID[i], HLSCL_ACC, A);
        std::cout << "Set Acceleration=" << (int)A << " for motor " << (int)ID[i] << " (ret=" << acc_ret << ")" << std::endl;
        usleep(100000);
        hlscl.CalibrationOfs(ID[i]);
        usleep(100000);
    }
    usleep(500000);
    
    while(1){
        for(size_t i=0; i<sizeof(ID)/sizeof(ID[0]); i++){
            hlscl.WritePosEx(ID[i], P1, V, A, T);
        }
        std::cout<<"pos = "<<static_cast<int>(P1)<<std::endl;
        sleep(2);

        for(size_t i=0; i<sizeof(ID)/sizeof(ID[0]); i++){
            hlscl.WritePosEx(ID[i], P0, V, A, T);
        }
        std::cout<<"pos = "<<static_cast<int>(P0)<<std::endl;
        sleep(2);
    }
    hlscl.end();
    return 1;
}
