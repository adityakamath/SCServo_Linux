/**
 * @file WritePWM.cpp
 * @brief Open-loop PWM, one servo at a time
 *
 * HLS version of sandbox/sts_examples/WritePWM. Servo ID 1 at 1000000 baud. For more servos, add IDs and one value per servo in each array.
 * PWM range: -1000 to 1000. In PWM mode any write to register 44 turns the torque on.
 * WARNING: the shafts move. Keep them free. Press Ctrl+C to stop.
 *
 * Usage: ./WritePWM /dev/ttyUSB0
 */
#include <iostream>
#include <csignal>
#include <scservo/SCServo.h>

HLSCL hlscl;

u8 ID[1] = {1};
s16 Zero[1] = {0};

s16 Pwm1[1] = {500};
s16 Pwm2[1] = {-500};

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
        int init_ret = hlscl.InitMotor(ID[i], 3, 1);
        std::cout << "Initialize motor " << (int)ID[i] << " in PWM mode (ret=" << init_ret << ")" << std::endl;
        usleep(100000);
    }
    usleep(500000);
    
    while(1){
        for(int i=0; i<sizeof(ID)/sizeof(ID[0]); i++){
            hlscl.WritePwm(ID[i], Pwm1[i]);
        }
        std::cout<<"PWM = "<<50<<"%"<<std::endl;
        sleep(2);
        
        for(int i=0; i<sizeof(ID)/sizeof(ID[0]); i++){
            hlscl.WritePwm(ID[i], Zero[i]);
        }
        std::cout<<"PWM = "<<0<<"%"<<std::endl;
        sleep(2);

        for(int i=0; i<sizeof(ID)/sizeof(ID[0]); i++){
            hlscl.WritePwm(ID[i], Pwm2[i]);
        }
        std::cout<<"PWM = "<<-50<<"%"<<std::endl;
        sleep(2);
        
        for(int i=0; i<sizeof(ID)/sizeof(ID[0]); i++){
            hlscl.WritePwm(ID[i], Zero[i]);
        }
        std::cout<<"PWM = "<<0<<"%"<<std::endl;
        sleep(2);
    }
    hlscl.end();
    return 1;
}
