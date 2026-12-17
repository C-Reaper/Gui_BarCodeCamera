#include "/home/codeleaded/System/Static/Library/BarCode.h"
#include "../src/BarCodeCodes.h"

typedef struct BarCode_TestState {
	unsigned int passed;
	unsigned int failed;
} BarCode_TestState;

const BarCode BARCODE_TEST_LEGACY_CODES[] = {
	0x3bcd11bbf0744cffULL,
	0x1326e53172768b23ULL,
	0x2286fa3ff80dd449ULL,
	0x4ca194b3a8a30925ULL,
	0x659638ab7f8cf8a3ULL,
	0x578fad6f6d6712f7ULL,
	0x4ead5338661be08dULL,
	0x1c73a8bd4cc4ed18ULL,
	0x5338c014469c1687ULL,
	0x64ac5f5b0097700aULL,
	0x6b8410ae0c454e6cULL,
	0x1d352e5ecd16d49fULL
};

const BarCode BARCODE_TEST_LEGACY_UNKNOWN[] = {
	0x9062802e154a5212ULL,
	0x64a97009546c3308ULL,
	0x0dae9352ec551785ULL
};

void BarCode_Test_FormatHex(char* output,size_t output_size,const BarCode_Data* code){
	if(!output || output_size == 0U) return;
	if(!code || !code->bytes){
		snprintf(output,output_size,"<none>");
		return;
	}

	size_t offset = 0U;
	for(unsigned int i = 0;i<code->length && offset + 2U < output_size;i++){
		const int written = snprintf(output + offset,output_size - offset,"%02X",code->bytes[i]);
		if(written < 0) return;
		offset += (size_t)written;
	}
	output[offset] = '\0';
}

void BarCode_Test_Image(BarCode_TestState* state,BarCode_Selection* selection,const char* path,int expected_index){
	Sprite image = Sprite_Load((char*)path);
	if(!image.img){
		printf("[FAIL] %-31s image could not be loaded\n",path);
		state->failed++;
		return;
	}

	BarCode_Data found = BarCode_Scan_Data(selection,&image);
	const int found_index = BarCode_Selection_Find_Data(selection,&found);
	char found_hex[BARCODE_PAYLOAD_BYTES * 2U + 1U];
	BarCode_Test_FormatHex(found_hex,sizeof(found_hex),&found);
	const char passed = expected_index < 0 ? found_index < 0 : found_index == expected_index;

	if(passed){
		if(expected_index < 0)
			printf("[PASS] %-31s unknown barcode rejected\n",path);
		else
			printf("[PASS] %-31s decoded code #%02d (%s)\n",path,found_index,found_hex);
		state->passed++;
	}else{
		if(expected_index < 0)
			printf("[FAIL] %-31s unknown barcode decoded as #%02d (%s)\n",path,found_index,found_hex);
		else
			printf("[FAIL] %-31s expected #%02d, got #%02d (%s)\n",
				path,expected_index,found_index,found_hex);
		state->failed++;
	}
	BarCode_Data_Free(&found);
	Sprite_Free(&image);
}

void BarCode_Test_Unit(BarCode_TestState* state){
	BarCode_Selection selection = BarCode_Selection_Make((BarCode[]){
		BARCODE_TEST_LEGACY_CODES[0],
		BARCODE_TEST_LEGACY_CODES[1],
		BARCODE_TEST_LEGACY_CODES[2],
		BARCODE_TEST_LEGACY_CODES[3],
		BARCODE_TEST_LEGACY_CODES[4],
		BARCODE_TEST_LEGACY_CODES[5],
		BARCODE_TEST_LEGACY_CODES[6],
		BARCODE_TEST_LEGACY_CODES[7],
		BARCODE_TEST_LEGACY_CODES[8],
		BARCODE_TEST_LEGACY_CODES[9],
		BARCODE_TEST_LEGACY_CODES[10],
		BARCODE_TEST_LEGACY_CODES[11],
		BARCODE_ERROR
	});

	const Vic2 corrected = BarCode_Selection_Closest(&selection,BARCODE_TEST_LEGACY_CODES[0] ^ 0x25ULL);
	if(corrected.x == 0 && corrected.y == 3){
		printf("[PASS] %-31s 3-bit correction\n","known code with bit errors");
		state->passed++;
	}else{
		printf("[FAIL] %-31s got index %d, distance %d\n","known code with bit errors",corrected.x,corrected.y);
		state->failed++;
	}

	if(BarCode_Selection_Closest(&selection,0ULL).x < 0){
		printf("[PASS] %-31s distant bit pattern rejected\n","unknown bit pattern");
		state->passed++;
	}else{
		printf("[FAIL] %-31s was incorrectly corrected\n","unknown bit pattern");
		state->failed++;
	}
	for(unsigned int i = 0;i<sizeof(BARCODE_TEST_LEGACY_UNKNOWN) / sizeof(BARCODE_TEST_LEGACY_UNKNOWN[0]);i++){
		BarCode_Data unknown = BarCode_Data_FromU64(BARCODE_TEST_LEGACY_UNKNOWN[i]);
		if(BarCode_Selection_Closest_Data(&selection,&unknown).x < 0){
			printf("[PASS] %-31s unknown code #%02u not in codebook\n","unknown codeword",i);
			state->passed++;
		}else{
			printf("[FAIL] %-31s unknown codeword matched a registered code\n","unknown codeword");
			state->failed++;
		}
		BarCode_Data_Free(&unknown);
	}

	BarCode_Selection short_distance = BarCode_Selection_New(1U);
	const unsigned char short_codes[][1] = { { 0x00U },{ 0x0FU } };
	BarCode_Selection_Add(&short_distance,short_codes[0],1U);
	BarCode_Selection_Add(&short_distance,short_codes[1],1U);
	const BarCode_Data near = { .bytes = (unsigned char[]){ 0x07U },.length = 1U };
	const BarCode_Data tie = { .bytes = (unsigned char[]){ 0x03U },.length = 1U };
	const Vic2 safe_correction = BarCode_Selection_Closest_Data(&short_distance,&near);
	if(safe_correction.x == 1 && safe_correction.y == 1 &&
		BarCode_Selection_Closest_Data(&short_distance,&tie).x < 0){
		printf("[PASS] %-31s correction limited by codebook distance\n","unique correction radius");
		state->passed++;
	}else{
		printf("[FAIL] %-31s exceeded unique correction radius\n","unique correction radius");
		state->failed++;
	}

	BarCode_Selection_Free(&short_distance);
	BarCode_Selection_Free(&selection);
}

void BarCode_Test_Lengths(BarCode_TestState* state){
	const BarCode_Len lengths[] = { 1U,2U,3U,8U,10U,16U,32U,64U };
	for(unsigned int n = 0;n<sizeof(lengths) / sizeof(lengths[0]);n++){
		const BarCode_Len length = lengths[n];
		BarCode_Data expected = BarCode_Data_New(length);
		for(unsigned int i = 0;i<length;i++)
			expected.bytes[i] = (unsigned char)(i * 37U + length * 11U);

		BarCode_Selection selection = BarCode_Selection_New(length);
		BarCode_Selection_Add(&selection,expected.bytes,length);
		Sprite image = BarCode_Generate_Data(&expected,3U,80U);
		BarCode_Data found = BarCode_Scan_Data(&selection,&image);
		if(BarCode_Data_Equal(&expected,&found)){
			printf("[PASS] %-31s %u-byte payload\n","variable byte length",length);
			state->passed++;
		}else{
			printf("[FAIL] %-31s %u-byte payload not decoded\n","variable byte length",length);
			state->failed++;
		}

		if(n == 0U && image.img){
			for(unsigned int i = 0;i<image.w * image.h;i++)
				image.img[i] ^= 0x00FFFFFFU;
			BarCode_Data inverted = BarCode_Scan_Data(&selection,&image);
			if(BarCode_Data_Equal(&expected,&inverted)){
				printf("[PASS] %-31s inverted camera polarity\n","polarity handling");
				state->passed++;
			}else{
				printf("[FAIL] %-31s inverted polarity not decoded\n","polarity handling");
				state->failed++;
			}
			BarCode_Data_Free(&inverted);

			for(unsigned int y = 0;y<image.h;y++){
				for(unsigned int x = 0;x<image.w / 2U;x++){
					const unsigned int opposite = image.w - x - 1U;
					const unsigned int tmp = image.img[y * image.w + x];
					image.img[y * image.w + x] = image.img[y * image.w + opposite];
					image.img[y * image.w + opposite] = tmp;
				}
			}
			BarCode_Data mirrored = BarCode_Scan_Data(&selection,&image);
			if(BarCode_Data_Equal(&expected,&mirrored)){
				printf("[PASS] %-31s mirrored camera image\n","orientation handling");
				state->passed++;
			}else{
				printf("[FAIL] %-31s mirrored image not decoded\n","orientation handling");
				state->failed++;
			}
			BarCode_Data_Free(&mirrored);
		}

		BarCode_Data_Free(&found);
		Sprite_Free(&image);
		BarCode_Selection_Free(&selection);
		BarCode_Data_Free(&expected);
	}

	BarCode_Selection legacy_selection = BarCode_Selection_Make((BarCode[]){
		BARCODE_TEST_LEGACY_CODES[0],BARCODE_ERROR
	});
	Sprite legacy_image = BarCode_Generate(BARCODE_TEST_LEGACY_CODES[0],400U,180U);
	if(BarCode_Scan(&legacy_selection,&legacy_image) == BARCODE_TEST_LEGACY_CODES[0]){
		printf("[PASS] %-31s 64-bit compatibility wrapper\n","legacy API wrapper");
		state->passed++;
	}else{
		printf("[FAIL] %-31s generated frame did not decode\n","legacy API wrapper");
		state->failed++;
	}
	Sprite_Free(&legacy_image);
	BarCode_Selection_Free(&legacy_selection);
}

void BarCode_Test_CompactFrame(BarCode_TestState* state){
	BarCode_Selection selection = BarCode_Selection_New(BARCODE_PAYLOAD_BYTES);
	for(unsigned int i = 0;i<BARCODE_CODE_COUNT;i++)
		BarCode_Selection_Add(&selection,BARCODE_CODES[i],BARCODE_PAYLOAD_BYTES);

	BarCode_Data expected = BarCode_Data_New(BARCODE_PAYLOAD_BYTES);
	if(expected.bytes)
		memcpy(expected.bytes,BARCODE_CODES[0],BARCODE_PAYLOAD_BYTES);

	Sprite frame = BarCode_Generate_Data(&expected,4U,360U);
	if(frame.img && frame.w == 896U && frame.h == 360U &&
		BarCode_Frame_ModuleCount(BARCODE_PAYLOAD_BYTES) == 224U){
		printf("[PASS] %-31s 224 modules at 4 pixels/module\n","compact frame dimensions");
		state->passed++;
	}else{
		printf("[FAIL] %-31s incorrect compact frame dimensions\n","compact frame dimensions");
		state->failed++;
	}
	Sprite_Free(&frame);

	for(unsigned int test = 0U;test<2U;test++){
		frame = BarCode_Generate_Data(&expected,4U,360U);
		const unsigned int payload_bits = BARCODE_PAYLOAD_BYTES * 8U;
		const unsigned int first_payload_module =
			BARCODE_PILOT_BITS + BARCODE_SYNC_BITS +
			BARCODE_LENGTH_BITS * BARCODE_LENGTH_COPIES;
		const unsigned int first_crc_module = first_payload_module + payload_bits;
		const unsigned int damaged_module = test == 0U ? first_payload_module : first_crc_module;
		if(frame.img){
			for(unsigned int y = 0U;y<frame.h;y++){
				for(unsigned int x = damaged_module * 4U;x<(damaged_module + 1U) * 4U;x++)
					frame.img[y * frame.w + x] ^= 0x00FFFFFFU;
			}
		}

		BarCode_Data found = BarCode_Scan_Data(&selection,&frame);
		if(BarCode_Data_Equal(&expected,&found)){
			printf("[PASS] %-31s %s\n",
				test == 0U ? "payload bit recovery" : "CRC copy recovery",
				test == 0U ? "payload recovered from registered CRC" : "second checksum copy used");
			state->passed++;
		}else{
			printf("[FAIL] %-31s %s\n",
				test == 0U ? "payload bit recovery" : "CRC copy recovery",
				test == 0U ? "damaged payload was not recovered" : "damaged checksum was not recovered");
			state->failed++;
		}
		BarCode_Data_Free(&found);
		Sprite_Free(&frame);
	}

	BarCode_Data_Free(&expected);
	BarCode_Selection_Free(&selection);
}

void BarCode_Test_Camera_Frame(BarCode_TestState* state){
	BarCode_Data expected = BarCode_Data_New(BARCODE_PAYLOAD_BYTES);
	if(!expected.bytes){
		printf("[FAIL] %-31s expected code allocation failed\n","full camera frame");
		state->failed++;
		return;
	}
	memcpy(expected.bytes,BARCODE_CODES[0],BARCODE_PAYLOAD_BYTES);
	BarCode_Selection selection = BarCode_Selection_New(BARCODE_PAYLOAD_BYTES);
	if(!BarCode_Selection_Add(&selection,BARCODE_CODES[0],BARCODE_PAYLOAD_BYTES)){
		printf("[FAIL] %-31s selection allocation failed\n","full camera frame");
		state->failed++;
		BarCode_Data_Free(&expected);
		BarCode_Selection_Free(&selection);
		return;
	}
	Sprite frame = BarCode_Generate_Data(&expected,2U,260U);
	Sprite camera = Sprite_New(1920,1080);
	if(!frame.img || !camera.img){
		printf("[FAIL] %-31s frame allocation failed\n","full camera frame");
		state->failed++;
	}else{
		for(unsigned int y = 0;y<camera.h;y++){
			for(unsigned int x = 0;x<camera.w;x++){
				const unsigned int c = ((x / 31U + y / 23U) % 2U) ? 0xFFB6A88EU : 0xFF9FB5B3U;
				camera.img[y * camera.w + x] = c;
			}
		}
		const unsigned int ox = (camera.w - frame.w) / 2U;
		const unsigned int oy = 410U;
		for(unsigned int y = 0;y<frame.h;y++)
			memcpy(camera.img + (oy + y) * camera.w + ox,frame.img + y * frame.w,sizeof(Pixel) * frame.w);

		BarCode_Data found = BarCode_Scan_Data(&selection,&camera);
		if(BarCode_Data_Equal(&expected,&found)){
			printf("[PASS] %-31s whole 1920x1080 camera frame\n","camera-sized image");
			state->passed++;
		}else{
			printf("[FAIL] %-31s code outside center crop not found\n","camera-sized image");
			state->failed++;
		}
		BarCode_Data_Free(&found);
	}
	Sprite_Free(&camera);
	Sprite_Free(&frame);
	BarCode_Data_Free(&expected);
	BarCode_Selection_Free(&selection);
}

int main(void){
	BarCode_TestState state = { 0U,0U };
	BarCode_Selection selection = BarCode_Selection_New(BARCODE_PAYLOAD_BYTES);
	for(unsigned int i = 0;i<BARCODE_CODE_COUNT;i++)
		BarCode_Selection_Add(&selection,BARCODE_CODES[i],BARCODE_PAYLOAD_BYTES);

	printf("=== Barcode scanner tests ===\n");
	printf("Known codes: %u | payload size: %u bits | unknown payloads: %u\n",
		BARCODE_CODE_COUNT,BARCODE_PAYLOAD_BYTES * 8U,BARCODE_UNKNOWN_COUNT);

	for(int i = 0;i<(int)BARCODE_CODE_COUNT;i++){
		char path[64];
		snprintf(path,sizeof(path),"./data/BarCode_Code%02d.png",i);
		BarCode_Test_Image(&state,&selection,path,i);
	}
	for(unsigned int i = 0;i<BARCODE_UNKNOWN_COUNT;i++){
		char path[64];
		snprintf(path,sizeof(path),"./data/BarCode_Unknown%02u.png",i);
		BarCode_Test_Image(&state,&selection,path,-1);
	}

	BarCode_Test_Unit(&state);
	BarCode_Test_Lengths(&state);
	BarCode_Test_CompactFrame(&state);
	BarCode_Test_Camera_Frame(&state);

	printf("=== Testinfo: %u passed, %u failed, %u total ===\n",
		state.passed,state.failed,state.passed + state.failed);
	BarCode_Selection_Free(&selection);
	return state.failed ? 1 : 0;
}
