//Copyright (c) 2011-2020 <>< Charles Lohr - Under the MIT/x11 or NewBSD License you choose.
// NO WARRANTY! NO GUARANTEE OF SUPPORT! USE AT YOUR OWN RISK

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <string.h>
#include "os_generic.h"
#include <asset_manager.h>
#include <asset_manager_jni.h>
#include <android_native_app_glue.h>
#include <android/sensor.h>
#include "CNFGAndroid.h"
#include <android/log.h>

#define CNFG_IMPLEMENTATION
#define CNFG3D

#include "CNFG.h"
#include <GLES2/gl2.h>


#define LOG_TAG "MyApp"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)


#define MAX_VERTICES 100000
#define MAX_FACES 100000
#define CANVAS_W 500
#define CANVAS_H 500
#define PALETTE_X 520
#define PALETTE_Y 20
#define PALETTE_SIZE 100 
#define PALETTE_GAP 30


#define CANVAS_SCREEN_X 0
#define CANVAS_SCREEN_Y 0

float mountainangle;
float mountainoffsetx;
float mountainoffsety;

int SquareX = -1;
int SquareY = -1;
uint32_t Canvas[CANVAS_W * CANVAS_H];
void DrawSquare3(int x, int y);
void DrawSquareLine(int x0, int y0, int x1, int y1);
void PutPixel(int x, int y, uint32_t color);
void DrawTouchDot(int x, int y);
uint32_t BrushColor = 0xffffffff;   // brush color variable
int MouseDown = 0;
int LastX = 0;
int LastY = 0;
int activePointer = 0;
int pointerLocked = 0;
int activeColor;
volatile int touchX = -1;
volatile int touchY = -1;
volatile int touchDown = 0;


ASensorManager * sm;
const ASensor * as;
bool no_sensor_for_gyro = false;
ASensorEventQueue* aeq;
ALooper * l;


short screenx = 0;
short screeny = 0;


void SetupIMU()
{
	sm = ASensorManager_getInstance();
	as = ASensorManager_getDefaultSensor( sm, ASENSOR_TYPE_GYROSCOPE );
	no_sensor_for_gyro = as == NULL;
	l = ALooper_prepare( ALOOPER_PREPARE_ALLOW_NON_CALLBACKS );
	aeq = ASensorManager_createEventQueue( sm, (ALooper*)&l, 0, 0, 0 ); //XXX??!?! This looks wrong.
	if(!no_sensor_for_gyro) {
		ASensorEventQueue_enableSensor( aeq, as);
		printf( "setEvent Rate: %d\n", ASensorEventQueue_setEventRate( aeq, as, 10000 ) );
	}

}

float accx, accy, accz;
int accs;

void AccCheck()
{
	if(no_sensor_for_gyro) {
		return;
	}

	ASensorEvent evt;
	do
	{
		ssize_t s = ASensorEventQueue_getEvents( aeq, &evt, 1 );
		if( s <= 0 ) break;
		accx = evt.vector.v[0];
		accy = evt.vector.v[1];
		accz = evt.vector.v[2];
		mountainangle /*degrees*/ -= accz;// * 3.1415 / 360.0;// / 100.0;
		mountainoffsety += accy;
		mountainoffsetx += accx;
		accs++;
	} while( 1 );
}

unsigned frames = 0;
unsigned long iframeno = 0;

void AndroidDisplayKeyboard(int pShow);

int lastbuttonx = 0;
int lastbuttony = 0;
int lastmotionx = 0;
int lastmotiony = 0;
int lastbid = 0;
int lastmask = 0;
int lastkey, lastkeydown;

static int keyboard_up;

void HandleKey( int keycode, int bDown )
{
	lastkey = keycode;
	lastkeydown = bDown;
	if( keycode == 10 && !bDown ) { keyboard_up = 0; AndroidDisplayKeyboard( keyboard_up );  }

	if( keycode == 4 ) { AndroidSendToBack( 1 ); } //Handle Physical Back Button.
	
        if(!bDown)
        return;
}

void HandleButton(int x, int y, int button, int bDown)
{
    LOGI("BUTTON: %d %d %d", x, y, bDown);

    lastbuttonx = x;
    lastbuttony = y;
    touchX = x;
    touchY = y;
    touchDown = bDown;
    
    if(!bDown) return;

    int sz = PALETTE_SIZE;
    int gap = PALETTE_GAP;

    if(PointInRect(x,y,PALETTE_X,PALETTE_Y + 0*(sz+gap), sz, sz)) {
        BrushColor = 0xFFFFFFFF; //white
        activeColor = 0;
        }
    else if(PointInRect(x,y,PALETTE_X,PALETTE_Y + 1*(sz+gap), sz, sz)) {
        BrushColor = 0xFF0000FF; //red
        activeColor = 1;
        }
    else if(PointInRect(x,y,PALETTE_X,PALETTE_Y + 2*(sz+gap), sz, sz)) {
        BrushColor = 0x00FF00FF; //green
        activeColor = 2;
        }
    else if(PointInRect(x,y,PALETTE_X,PALETTE_Y + 3*(sz+gap), sz, sz)) {
        BrushColor = 0x0000FFFF; //blue
        activeColor = 3;
        }
}

void HandleMotion(int x, int y, int mask)
{
    LOGI("MOTION: %d %d", x, y);

    touchX = x;
    touchY = y;
}

void ClearCanvas(uint32_t color)
{
    for(int i = 0; i < CANVAS_W * CANVAS_H; i++)
        Canvas[i] = color;
}

void DrawPalette()
{
    int x = PALETTE_X;
    int y = PALETTE_Y;

    int sz = PALETTE_SIZE;
    int gap = PALETTE_GAP;

    // white
    CNFGColor(0xffffffff);
    CNFGTackRectangle(x, y + 0*(sz + gap),
                         x + sz, y + 0*(sz + gap) + sz);

    // red
    CNFGColor(0xff0000ff);
    CNFGTackRectangle(x, y + 1*(sz + gap),
                         x + sz, y + 1*(sz + gap) + sz);

    // green
    CNFGColor(0x00ff00ff);
    CNFGTackRectangle(x, y + 2*(sz + gap),
                         x + sz, y + 2*(sz + gap) + sz);

    // blue
    CNFGColor(0x0000ffff);
    CNFGTackRectangle(x, y + 3*(sz + gap),
                         x + sz, y + 3*(sz + gap) + sz);
}
/*
void DrawPalette()
{
    int x = PALETTE_X;
    int y = PALETTE_Y;

    CNFGColor(0xffffffff);
    CNFGTackRectangle(x, y, x+40, y+40); // white

    CNFGColor(0xff0000ff);
    CNFGTackRectangle(x, y+50, x+40, y+90); // red

    CNFGColor(0x00ff00ff);
    CNFGTackRectangle(x, y+100, x+40, y+140); // green

    CNFGColor(0x0000ffff);
    CNFGTackRectangle(x, y+150, x+40, y+190); // blue
}*/

int PointInRect(int x, int y, int rx, int ry, int rw, int rh)
{
    return (x >= rx && x < rx + rw && y >= ry && y < ry + rh);
}


void DrawTouchDot(int x, int y)
{
    int cx = ScreenToCanvasX(x);
    int cy = ScreenToCanvasY(y);

    for(int yy = -5; yy <= 5; yy++)
    {
        for(int xx = -5; xx <= 5; xx++)
        {
            PutPixel(cx + xx, cy + yy, BrushColor); 
        }
    }
}

void PutPixel(int x, int y, uint32_t color)
{
    if(x < 0 || x >= CANVAS_W)
        return;

    if(y < 0 || y >= CANVAS_H)
        return;

    Canvas[y * CANVAS_W + x] = color;
}


void DrawSquare3(int x, int y)
{
    for(int yy = 0; yy < 20; yy++)
    {
        for(int xx = 0; xx < 20; xx++)
        {
            PutPixel(x + xx, y + yy, BrushColor);
        }
    }
}


extern struct android_app * gapp;

void HandleDestroy()
{
	printf( "Destroying\n" );
	exit(10);
}

volatile int suspended;

void HandleSuspend()
{
	suspended = 1;
}

void HandleResume()
{
	suspended = 0;
}

void DrawSquare2(void)
{
    if(SquareX < 0)
        return;

    //CNFGColor(0xffffffff);   // green

    CNFGTackRectangle(
        SquareX - 10,
        SquareY - 10,
        SquareX + 10,
        SquareY + 10);
}

int ScreenToCanvasX(int x)
{
    return x - CANVAS_SCREEN_X;
}

int ScreenToCanvasY(int y)
{
    return y - CANVAS_SCREEN_Y;
}

void DrawSquareLine(int x0, int y0, int x1, int y1)
{
    int dx = abs(x1 - x0);
    int sx = x0 < x1 ? 1 : -1;

    int dy = -abs(y1 - y0);
    int sy = y0 < y1 ? 1 : -1;

    int err = dx + dy;

    while(1)
    {
        DrawSquare3(x0, y0);  // stamp square

        if(x0 == x1 && y0 == y1)
            break;

        int e2 = err * 2;

        if(e2 >= dy)
        {
            err += dy;
            x0 += sx;
        }

        if(e2 <= dx)
        {
            err += dx;
            y0 += sy;
        }
    }
}


int main()
{
	int x, y;
	double ThisTime;
	double LastFPSTime = OGGetAbsoluteTime();
	int linesegs = 0;

	CNFGBGColor = 0x000010ff;
	CNFGSetupFullscreen( "RawDrawAndroid Paint", 1 );
	
	ClearCanvas(0x000000ff);    // clear to black canvas
	
	//CNFGTackRectangle(0, 0, 100, 100);
	//glEnable(GL_DEPTH_TEST); // enable Z-buffer


    	//program = createProgram(vertexShaderSrc, fragmentShaderSrc);
    	//SetupBuffers();

	
	//LoadOBJ("bunny.obj");
	//LOGI("vertexCount: %d", vertexCount);
	//LOGI("indexCount: %d", indexCount);
	float modelScale = 0.0f;
	float angle = 0.0f;
	//FitModelToCamera(vertices, vertexCount, &camera, &modelScale);
	//FitModelToScreen(vertices, vertexCount, &camera, NULL);
	//UploadModel();
	
	
	
/*
	const char * assettext = "Not Found";
	
	AAsset * file = AAssetManager_open( gapp->activity->assetManager, "asset.txt", AASSET_MODE_BUFFER );
	if( file )
	{
		size_t fileLength = AAsset_getLength(file);
		char * temp = malloc( fileLength + 1);
		memcpy( temp, AAsset_getBuffer( file ), fileLength );
		temp[fileLength] = 0;
		assettext = temp;
	}
	*/
	SetupIMU();


	while(1)
	{
		int i, pos;
		iframeno++;

		CNFGHandleInput();
		AccCheck();

		if( suspended ) { usleep(50000); continue; }

		
		CNFGGetDimensions( &screenx, &screeny );
		
		CNFGClearFrame();
		
		if(touchDown)
		{
		    int x = touchX;
		    int y = touchY;
		    
		    DrawTouchDot(x, y);
		}
		
		//DrawSquare2();
		DrawPalette();
		CNFGBlitImage(Canvas, 0, 0, CANVAS_W, CANVAS_H);
		
		CNFGColor(0xffffffff);
		CNFGPenX = 0; CNFGPenY = 600;
		char st[50];
		sprintf( st, "%dx%d %d %d %d %d %d %d\n%d %d\n%5.2f %5.2f %5.2f %d\n %d\n %08X", screenx, screeny, lastbuttonx, lastbuttony, lastmotionx, lastmotiony, lastkey, lastkeydown, lastbid, lastmask, accx, accy, accz, accs, activeColor, BrushColor );
		CNFGDrawText( st, 10 );
		CNFGSetLineWidth( 2 );

		//glBindFramebuffer(GL_FRAMEBUFFER, 0);


		//glViewport(0, 0, screenx, screeny);
		
		//glClearColor(0.1f,0.1f,0.3f,1.0f);
		//glClear(GL_COLOR_BUFFER_BIT);
		//glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		
		//RenderFrame(angle);
		//angle += 0.01f; // slow rotation
		
		//On Android, CNFGSwapBuffers must be called, and CNFGUpdateScreenWithBitmap does not have an implied framebuffer swap.
		CNFGSwapBuffers(); 
		
		frames++;
		
		ThisTime = OGGetAbsoluteTime();
		if( ThisTime > LastFPSTime + 1 )
		{
			//printf( "FPS: %d\n", frames );
			frames = 0;
			linesegs = 0;
			LastFPSTime+=1;
		}

	}

	return(0);
}

