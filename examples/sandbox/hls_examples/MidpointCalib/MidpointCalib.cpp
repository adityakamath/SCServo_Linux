/**
 * @file MidpointCalib.cpp
 * @brief Set the present position of each servo as the midpoint (2048)
 *
 * HLS version of sandbox/sts_examples/MidpointCalib. Servo IDs 7, 8, 9 at 1000000 baud.
 * Uses HLS instruction 0x0B. The result is stored in EEPROM.
 * WARNING: this changes the stored zero of each servo.
 *
 * Usage: ./MidpointCalib /dev/ttyUSB0
 */
#include <iostream>
#include <scservo/SCServo.h>

HLSCL hlscl;

u8 ID[3] = {7, 8, 9};

int main(int argc, char **argv)
{
    if(argc<2){
        std::cout<< "argc error!"<<std::endl;
        return 0;
    }
    
    std::cout<<"serial:"<<argv[1]<<std::endl;
    if(!hlscl.begin(1000000, argv[1])){
        std::cout<<"Failed to init hls motor!"<<std::endl;
        return 0;
    }

    for(size_t i=0; i<sizeof(ID)/sizeof(ID[0]); i++){
        hlscl.InitMotor(ID[i], 0, 1);
        usleep(100000);
        hlscl.CalibrationOfs(ID[i]);
    }

    std::cout<<"Calibration complete!"<<std::endl;
    hlscl.end();
    return 1;
}
