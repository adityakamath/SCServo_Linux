/**
 * @file WriteSpeed.cpp
 * @brief Velocity control, one servo at a time
 *
 * HLS version of sandbox/sts_examples/WriteSpeed. Servo ID 1 at 1000000 baud. For more servos, add IDs and one value per servo in each array.
 * Speed unit: 50 steps/s (0 stops). Current limit unit: 6.5 mA (0 gives no motion).
 * WARNING: the shafts move. Keep them free. Press Ctrl+C to stop.
 *
 * Usage: ./WriteSpeed /dev/ttyUSB0
 */
#include <iostream>
#include <csignal>
#include <scservo/SCServo.h>

HLSCL hlscl;

u8 ID[1] = {1};
s16 Zero[1] = {0};

s16 Speed1[1] = {-34};
s16 Speed2[1] = {34};
u8 Acc[1] = {50};

u16 T = 300;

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
        int init_ret = hlscl.InitMotor(ID[i], 1, 1);
        std::cout << "Initialize motor " << (int)ID[i] << " in velocity mode (ret=" << init_ret << ")" << std::endl;
        usleep(100000);
        int acc_ret = hlscl.writeByte(ID[i], HLSCL_ACC, Acc[i]);
        std::cout << "Set Acceleration=" << (int)Acc[i] << " for motor " << (int)ID[i] << " (ret=" << acc_ret << ")" << std::endl;
        usleep(100000);
    }
    usleep(500000);
    
    while(1){
        for(size_t i=0; i<sizeof(ID)/sizeof(ID[0]); i++){
            hlscl.WriteSpe(ID[i], Speed1[i], Acc[i], T);
        }
        std::cout<<"Speed = "<<50<<"%"<<std::endl;
        sleep(2);
        
        for(size_t i=0; i<sizeof(ID)/sizeof(ID[0]); i++){
            hlscl.WriteSpe(ID[i], Zero[i], Acc[i], T);
        }
        std::cout<<"Speed = "<<0<<"%"<<std::endl;
        sleep(2);

        for(size_t i=0; i<sizeof(ID)/sizeof(ID[0]); i++){
            hlscl.WriteSpe(ID[i], Speed2[i], Acc[i], T);
        }
        std::cout<<"Speed = "<<-50<<"%"<<std::endl;
        sleep(2);
        
        for(size_t i=0; i<sizeof(ID)/sizeof(ID[0]); i++){
            hlscl.WriteSpe(ID[i], Zero[i], Acc[i], T);
        }
        std::cout<<"Speed = "<<0<<"%"<<std::endl;
        sleep(2);
    }
    hlscl.end();
    return 1;
}
