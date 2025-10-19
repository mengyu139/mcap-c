#ifndef EDGE_CONFIG_H
#define EDGE_CONFIG_H

static const int Mcap_Write_Buffer_Max_Size = 1024 * 1024 * 5;     // 5MB
static const int Camera_Data_Protobuf_Max_Size = 1024 * 1024 * 3;  // 3MB
static const int Tactile_Sensor_Data_Protobuf_Max_Size = 1024;     // 1kB
static const int IMU_Sensor_Data_Protobuf_Max_Size = 256;
static const int Magnet_Encoder_Sensor_Data_Protobuf_Max_Size = 128;
static const int System_Info_Data_Protobuf_Max_Size = 1024;



// ring buffer
static const int RB_Cam_Frame_Max_Num = 30;
static const int RB_Tactile_Frame_Max_Num = 100;
static const int RB_IMU_Frame_Max_Num = 200;
static const int RB_Mag_Frame_Max_Num = 200;
static const int RB_System_Frame_Max_Num = 200;



#endif
