/**
 * @file WriteTorque.cpp
 * @brief Constant current (torque) control, one servo at a time
 *
 * HLS version of sandbox/sts_examples/WritePWM. Servo IDs 7, 8, 9 at 1000000 baud.
 * Torque unit: 6.5 mA (150 is about 1 A). In this mode any write to register 44 turns the torque on.
 * WARNING: the shafts move. Keep them free. Press Ctrl+C to stop. A free shaft reaches full speed.
 *
 * Usage: ./WriteTorque /dev/ttyUSB0
 */
#include <iostream>
#include <csignal>
#include <scservo/SCServo.h>

HLSCL hlscl;

u8 ID[3] = {7, 8, 9};
s16 Zero[3] = {0, 0, 0};

s16 Torque1[3] = {150, 150, 150};
s16 Torque2[3] = {-150, -150, -150};

void signalHandler(int signum) {
    if (signum == SIGINT) {
        for(int i=0; i<sizeof(ID)/sizeof(ID[0]); i++){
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

    for(int i=0; i<sizeof(ID)/sizeof(ID[0]); i++){
        int init_ret = hlscl.InitMotor(ID[i], 2, 1);
        std::cout << "Initialize motor " << (int)ID[i] << " in constant current mode (ret=" << init_ret << ")" << std::endl;
        usleep(100000);
    }
    usleep(150000);
    
    while(1){
        for(int i=0; i<sizeof(ID)/sizeof(ID[0]); i++){
            hlscl.WriteEle(ID[i], Torque1[i]);
        }
        std::cout<<"Torque = "<<150<<" units"<<std::endl;
        sleep(2);
        
        for(int i=0; i<sizeof(ID)/sizeof(ID[0]); i++){
            hlscl.WriteEle(ID[i], Zero[i]);
        }
        std::cout<<"Torque = "<<0<<" units"<<std::endl;
        sleep(2);

        for(int i=0; i<sizeof(ID)/sizeof(ID[0]); i++){
            hlscl.WriteEle(ID[i], Torque2[i]);
        }
        std::cout<<"Torque = "<<-150<<" units"<<std::endl;
        sleep(2);
        
        for(int i=0; i<sizeof(ID)/sizeof(ID[0]); i++){
            hlscl.WriteEle(ID[i], Zero[i]);
        }
        std::cout<<"Torque = "<<0<<" units"<<std::endl;
        sleep(2);
    }
    hlscl.end();
    return 1;
}
