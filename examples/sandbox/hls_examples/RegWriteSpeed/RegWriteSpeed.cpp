/**
 * @file RegWriteSpeed.cpp
 * @brief Buffered velocity writes, started together by RegWriteAction()
 *
 * HLS version of sandbox/sts_examples/RegWriteSpeed. Servo ID 1 at 1000000 baud. For more servos, add IDs and one value per servo in each array.
 * Speed unit: 50 steps/s (0 stops). Current limit unit: 6.5 mA (0 gives no motion).
 * WARNING: the shafts move. Keep them free. Press Ctrl+C to stop.
 *
 * Usage: ./RegWriteSpeed /dev/ttyUSB0
 */
#include <iostream>
#include <csignal>
#include <scservo/SCServo.h>

HLSCL hlscl;

u8 ID[1] = {1};
s16 Zero[1] = {0};

s16 Speed1[1] = {-68};
s16 Speed2[1] = {68};
u8 Acc[1] = {254};

u16 T = 300;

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
        hlscl.InitMotor(ID[i], 1, 1);
        usleep(100000);
    }
    
    while(1){
        for(int i=0; i<sizeof(ID)/sizeof(ID[0]); i++){
            hlscl.RegWriteSpe(ID[i], Speed1[i], Acc[i], T);
        }
        hlscl.RegWriteAction();
        std::cout<<"Speed = "<<50<<"%"<<std::endl;
        sleep(2);
        
        for(int i=0; i<sizeof(ID)/sizeof(ID[0]); i++){
            hlscl.RegWriteSpe(ID[i], Zero[i], Acc[i], T);
        }
        hlscl.RegWriteAction();
        std::cout<<"Speed = "<<0<<"%"<<std::endl;
        sleep(2);

        for(int i=0; i<sizeof(ID)/sizeof(ID[0]); i++){
            hlscl.RegWriteSpe(ID[i], Speed2[i], Acc[i], T);
        }
        hlscl.RegWriteAction();
        std::cout<<"Speed = "<<-50<<"%"<<std::endl;
        sleep(2);
        
        for(int i=0; i<sizeof(ID)/sizeof(ID[0]); i++){
            hlscl.RegWriteSpe(ID[i], Zero[i], Acc[i], T);
        }
        hlscl.RegWriteAction();
        std::cout<<"Speed = "<<0<<"%"<<std::endl;
        sleep(2);
    }
    hlscl.end();
    return 1;
}
