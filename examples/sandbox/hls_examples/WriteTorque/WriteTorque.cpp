/**
 * @file WriteTorque.cpp
 * @brief Constant current (torque) control, one servo at a time
 *
 * HLS version of sandbox/sts_examples/WritePWM. Servo ID 1 at 1000000 baud. For more servos, add IDs and one value per servo in each array.
 * Torque unit: 6.5 mA (60 is about 0.4 A). In this mode any write to register 44 turns the torque on.
 * WARNING: the shafts move. Keep them free. Press Ctrl+C to stop. The torque is cut above MAX_SPEED.
 *
 * Usage: ./WriteTorque /dev/ttyUSB0
 */
#include <iostream>
#include <csignal>
#include <cstdlib>
#include <scservo/SCServo.h>

HLSCL hlscl;

u8 ID[1] = {1};
s16 Zero[1] = {0};

s16 Torque1[1] = {60};
s16 Torque2[1] = {-60};

const int MAX_SPEED = 20;  // speed units, 20 = 1000 steps/s

// Hold a torque for 2 s. Cut it while the shaft is too fast, or when the read fails.
void writeTorque(const s16 torque[]) {
    for(int t=0; t<200; t++){
        for(size_t i=0; i<sizeof(ID)/sizeof(ID[0]); i++){
            bool ok = hlscl.FeedBack(ID[i]) != -1;
            int speed = hlscl.ReadSpeed(-1);
            hlscl.WriteEle(ID[i], ok && std::abs(speed) < MAX_SPEED ? torque[i] : 0);
        }
        usleep(10000);
    }
}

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
    usleep(60000);
    
    while(1){
        std::cout<<"Torque = "<<60<<" units"<<std::endl;
        writeTorque(Torque1);
        
        std::cout<<"Torque = "<<0<<" units"<<std::endl;
        writeTorque(Zero);

        std::cout<<"Torque = "<<-60<<" units"<<std::endl;
        writeTorque(Torque2);
        
        std::cout<<"Torque = "<<0<<" units"<<std::endl;
        writeTorque(Zero);
    }
    hlscl.end();
    return 1;
}
