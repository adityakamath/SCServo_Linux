/**
 * @file ReadData.cpp
 * @brief Feedback of all servos in SI units, once a second
 *
 * HLS version of sandbox/sts_examples/ReadData. Servo ID 1 at 1000000 baud. For more servos, add IDs and one value per servo in each array.
 * Speed unit: 50 steps/s. Current unit: 6.5 mA.
 * This program only reads.
 *
 * Usage: ./ReadData /dev/ttyUSB0
 */
#include <iostream>
#include <csignal>
#include <cmath>
#include <scservo/SCServo.h>

HLSCL hlscl;

u8 ID[1] = {1};

void signalHandler(int signum) {
    if (signum == SIGINT) {
        std::cout<<"Terminated!"<<std::endl;
        hlscl.end();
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
    
    while(1){
        float Pos[3];
        float Speed[3];
        float Load[3];
        float Voltage[3];
        float Temper[3];
        float Move[3];
        float Current[3];

        for(size_t i=0; i<sizeof(ID)/sizeof(ID[0]); i++){
            if(hlscl.FeedBack(ID[i])!=-1){
                Pos[i] = hlscl.ReadPos(ID[i])*2*M_PI/4096.0;
                Speed[i] = hlscl.ReadSpeed(ID[i])*50*2*M_PI/4096.0;
                Load[i] = hlscl.ReadLoad(ID[i])/10.0;
                Move[i] = hlscl.ReadMove(ID[i]);
                Temper[i] = hlscl.ReadTemper(ID[i]);
                Voltage[i] = hlscl.ReadVoltage(ID[i])/10.0;
                Current[i] = hlscl.ReadCurrent(ID[i])*6.5;
                std::cout<<"Motor="<<static_cast<int>(ID[i])<<" ";
                std::cout<<"Pos="<<Pos[i]<<"rad ";
                std::cout<<"Speed="<<Speed[i]<<"rad/sec ";
                std::cout<<"PWM="<<Load[i]<<"% ";
                std::cout<<"Move="<<Move[i]<<" ";
                std::cout<<"Temperature="<<Temper[i]<<"deg ";
                std::cout<<"Voltage="<<Voltage[i]<<"V ";
                std::cout<<"Current="<<Current[i]<<"mA ";
                std::cout<<std::endl;
                
            }else{
                std::cout<<"Motor="<<static_cast<int>(ID[i])<<" ";
                std::cout<<"read err"<<std::endl;
            }
        }
        std::cout<<"------------------------------------------------------"<<std::endl;
        sleep(1);
    }
    hlscl.end();
    return 1;
}
