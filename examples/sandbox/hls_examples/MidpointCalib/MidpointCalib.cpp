/**
 * @file MidpointCalib.cpp
 * @brief Set the present position of each servo as the midpoint (2048)
 *
 * HLS version of sandbox/sts_examples/MidpointCalib. Servo ID 1 at 1000000 baud. For more servos, add IDs and one value per servo in each array.
 * Uses HLS instruction 0x0B. The result is stored in EEPROM.
 * WARNING: this changes the stored zero of each servo.
 *
 * Usage: ./MidpointCalib /dev/ttyUSB0
 */
#include <iostream>
#include <scservo/SCServo.h>

HLSCL hlscl;

u8 ID[1] = {1};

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

    std::cout<<"This changes the stored zero of each servo. Type y to continue: ";
    char answer = 'n';
    std::cin>>answer;
    if(answer!='y'){
        std::cout<<"Cancelled"<<std::endl;
        return 0;
    }

    for(size_t i=0; i<sizeof(ID)/sizeof(ID[0]); i++){
        hlscl.InitMotor(ID[i], 0, 1);
        usleep(100000);
        std::cout<<"ID "<<(int)ID[i]<<": old offset (register 31) = "<<hlscl.readWord(ID[i], HLSCL_OFS_L)<<std::endl;
        hlscl.CalibrationOfs(ID[i]);
    }

    std::cout<<"Calibration complete!"<<std::endl;
    hlscl.end();
    return 1;
}
