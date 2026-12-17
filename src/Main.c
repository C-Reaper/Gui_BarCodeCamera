#include "/home/codeleaded/System/Static/Library/WindowEngine.h"
#include "/home/codeleaded/System/Static/Library/RLCamera.h"
#include "/home/codeleaded/System/Static/Library/BarCode.h"
#include "BarCodeCodes.h"

BarCode_Selection bcs;
RLCamera rlc;

void Setup(AlxWindow* w){
	bcs = BarCode_Selection_New(BARCODE_PAYLOAD_BYTES);
	for(unsigned int i = 0;i<BARCODE_CODE_COUNT;i++){
		if(!BarCode_Selection_Add(&bcs,BARCODE_CODES[i],BARCODE_PAYLOAD_BYTES))
			fprintf(stderr,"Failed to add barcode ID %u to the codebook.\n",i);
	}

#if defined __linux__
	if(access(RLCAMERA_DEVICE,F_OK) == 0)
		rlc = RLCamera_New(RLCAMERA_DEVICE,1920,1080);
	if(!rlc.running && strcmp(RLCAMERA_DEVICE,"/dev/video1") != 0 &&
		access("/dev/video1",F_OK) == 0)
		rlc = RLCamera_New("/dev/video1",1920,1080);
	if(rlc.running)
		printf("Camera opened successfully.\n");
#else
	rlc = RLCamera_New(RLCAMERA_DEVICE,1920,1080);
#endif
	ResizeAlxFont(24,24);
}

void Update(AlxWindow* w){
	int camera_width = 0;
	int camera_height = 0;
	Sprite camera = {
		.img = RLCamera_Get(&rlc,&camera_width,&camera_height),
		.w = 0U,
		.h = 0U
	};
	if(camera.img){
		camera.w = (unsigned int)camera_width;
		camera.h = (unsigned int)camera_height;
	}

	BarCode_Data code = BarCode_Data_Null(BARCODE_PAYLOAD_BYTES);
	int code_id = -1;
	if(camera.img){
		code = BarCode_Scan_Data(&bcs,&camera);
		code_id = BarCode_Selection_Find_Data(&bcs,&code);
	}

	Clear(BLACK);
	if(camera.img)
		Sprite_Render(WINDOW_STD_ARGS,&camera,0.0f,0.0f);

	char status[128];
	if(!rlc.running){
		snprintf(status,sizeof(status),"Kamera nicht geoeffnet; /dev/video0 oder /dev/video1 pruefen");
	}else if(!camera.img){
		snprintf(status,sizeof(status),"Warte auf Kamerabild...");
	}else if(code_id >= 0){
		char code_hex[BARCODE_PAYLOAD_BYTES * 2U + 1U];
		for(unsigned int i = 0;i<BARCODE_PAYLOAD_BYTES;i++)
			snprintf(code_hex + i * 2U,sizeof(code_hex) - i * 2U,"%02X",code.bytes[i]);
		snprintf(status,sizeof(status),"BARCODE ERKANNT  |  ID: %02d  |  CODE: %s",code_id,code_hex);
	}else{
		snprintf(status,sizeof(status),"Suche nach Barcode...  |  kein registrierter Code erkannt");
	}

	RenderRect(16,16,1500,64,0xFF101820);
	RenderCStr(status,32,32,WHITE);
	BarCode_Data_Free(&code);
	Sprite_Free(&camera);
}

void Delete(AlxWindow* w){
	RLCamera_Free(&rlc);
	BarCode_Selection_Free(&bcs);
}

int main(void){
	if(Create("Bar Code Camera",1920,1080,1,1,Setup,Update,Delete))
		Start();
	return 0;
}
