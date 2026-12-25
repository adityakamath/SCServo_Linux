/**
 * @file SyncWritePosition.cpp
 * @brief Position control of all servos in one packet
 *
 * HLS version of sandbox/sts_examples/SyncWritePosition. Servo ID 1 at 1000000 baud. For more servos, add IDs and one value per servo in each array.
 * Speed unit: 50 steps/s (0 stops). Current limit unit: 6.5 mA (0 gives no motion).
 * WARNING: the shafts move. Keep them free. Press Ctrl+C to stop.
 *
 * Usage: ./SyncWritePosition /dev/ttyUSB0
 */
#include <iostream>
#include <csignal>
#include <scservo/SCServo.h>

HLSCL hlscl;

u8 ID[1] = {1};
s16 P0[1] = {2048};
s16 P1[1] = {4095};
u16 V[1] = {48};
u16 T[1] = {300};
u8 A[1] = {50};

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
        hlscl.InitMotor(ID[i], 0, 1);
    }
    
    while(1){
        hlscl.SyncWritePosEx(ID, sizeof(ID)/sizeof(ID[0]), P1, V, A, T);
        std::cout<<"pos = 4095"<<std::endl;
        sleep(2);
  
        hlscl.SyncWritePosEx(ID, sizeof(ID)/sizeof(ID[0]), P0, V, A, T);
        std::cout<<"pos = 2048"<<std::endl;
        sleep(2);
    }
    hlscl.end();
    return 1;
}
