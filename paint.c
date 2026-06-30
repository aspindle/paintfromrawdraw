#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "os_generic.h"
#include <string.h>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "font.h"
#include <stdint.h>

#define CNFG3D
#define CNFG_IMPLEMENTATION


//#define CNFG_IMPLEMENTATION

#define CNFGOGL
#define CANVAS_W 500
#define CANVAS_H 500
#define PALETTE_X 520
#define PALETTE_Y 20

#include "CNFG.h"


unsigned long iframeno = 0;
float scale = 1.0;

int SquareX = -1;
int SquareY = -1;
uint32_t Canvas[CANVAS_W * CANVAS_H];
void DrawSquare3(int x, int y);
uint32_t BrushColor = 0xffffffff;   // brush color variable
int MouseDown = 0;
int LastX = 0;
int LastY = 0;

void HandleKey( int keycode, int bDown ) {
    printf( "Key: %d -> %d\n", keycode, bDown);    
    if (keycode == 97) {
	scale = scale * 1.05;
    }
    if (keycode == 115) {
	scale = scale * 0.95;
    }
    if (keycode == 65307) exit(0);
    
    if(!bDown)
    return;

    /*switch(keycode)
	{
	    case '1':
		BrushColor = 0xffffffff;   // White
		break;

	    case '2':
		BrushColor = 0xff0000ff;   // Red
		break;

	    case '3':
		BrushColor = 0x00ff00ff;   // Green
		break;

	    case '4':
		BrushColor = 0x0000ffff;   // Blue
		break;

	    case '5':
		BrushColor = 0xffff00ff;   // Yellow
		break;

	    case '6':
		BrushColor = 0xff00ffff;   // Magenta
		break;

	    case '7':
		BrushColor = 0x00ffffff;   // Cyan
		break;

	    case '8':
		BrushColor = 0x000000ff;   // Black (eraser if background is black)
		break;
	}*/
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


void HandleButton(int x, int y, int button, int bDown)
{
    if(button != 1)
        return;

    // =========================
    // MOUSE DOWN
    // =========================
    if(bDown)
    {
        MouseDown = 1;
        LastX = x;
        LastY = y;

        // ---------------------
        // PALETTE CLICK (RIGHT SIDE)
        // ---------------------
        if(x >= PALETTE_X)
        {
            int py = y;

            if(py >= 20 && py < 60)
                BrushColor = 0xffffffff; // white
            else if(py >= 70 && py < 110)
                BrushColor = 0xff0000ff; // red
            else if(py >= 120 && py < 160)
                BrushColor = 0x00ff00ff; // green
            else if(py >= 170 && py < 210)
                BrushColor = 0x0000ffff; // blue

            // IMPORTANT: don't draw on canvas
            return;
        }

        // ---------------------
        // CANVAS CLICK (LEFT SIDE)
        // ---------------------
        if(x >= 0 && x < CANVAS_W &&
           y >= 0 && y < CANVAS_H)
        {
            DrawSquare3(x, y);
        }
    }

    // =========================
    // MOUSE UP
    // =========================
    else
    {
        MouseDown = 0;
    }
}

void HandleMotion(int x, int y, int mask)
{
    if(!MouseDown)
        return;

    DrawSquareLine(LastX, LastY, x, y);

    LastX = x;
    LastY = y;
}

void HandleDestroy() { }
#define HMX 40
#define HMY 40
short screenx, screeny;
float Heightmap[HMX*HMY];
int mycube[] = {};
//char vertices[] = "";
typedef struct {
	float x, y, z;
} Vertex;
Vertex *vertices = NULL;
size_t count = 0;
unsigned char *image;
unsigned int* raw_image_data;

void DrawSquare() {
        
	//Dark Red Color Select
	CNFGColor( 0x800000ff ); 

	//Draw 50x50 box starting at 100,50
	CNFGTackRectangle( 100, 50, 150, 100 );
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

    CNFGColor(0xffffffff);
    CNFGTackRectangle(x, y, x+40, y+40); // white

    CNFGColor(0xff0000ff);
    CNFGTackRectangle(x, y+50, x+40, y+90); // red

    CNFGColor(0x00ff00ff);
    CNFGTackRectangle(x, y+100, x+40, y+140); // green

    CNFGColor(0x0000ffff);
    CNFGTackRectangle(x, y+150, x+40, y+190); // blue
}


void PutPixel(int x, int y, uint32_t color)
{
    if(x < 0 || x >= CANVAS_W)
        return;

    if(y < 0 || y >= CANVAS_H)
        return;

    Canvas[y * CANVAS_W + x] = color;
}

void DrawSquare2(void)
{
    if(SquareX < 0)
        return;

    CNFGColor(0xff0000ff);   // Red

    CNFGTackRectangle(
        SquareX - 10,
        SquareY - 10,
        SquareX + 10,
        SquareY + 10);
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


void DrawCube() {
	int x, y;
        float fdt = ((iframeno++)%(360*10))/10.0;
        float eye[3] = { (float)sin(fdt*(3.14159/180.0))*1, (float)cos(fdt*(3.14159/180.0))*1, 1 };
        float at[3] = { 0,0, 0 };
        float up[3] = { 0,0, 1 };

        //td stuff is in ...3D.c
        tdSetViewport( -1, -1, 1, 1, screenx, screeny );

        tdMode( tdPROJECTION );
        tdIdentity( gSMatrix );
        tdPerspective( 40, ((float)screenx)/((float)screeny), .1, 200., gSMatrix );

        tdMode( tdMODELVIEW );
        tdIdentity( gSMatrix );
        tdTranslate( gSMatrix, 0, 0, -40 );
        tdLookAt( gSMatrix, eye, at, up );

	int a_cube[] = {1,-1,-1,
                        1,-1,1,
                        -1,-1,1,
                        -1,-1,-1,
                        1,1,-1,
                        1,1,1,
                        -1,1,1,
                        -1,1,-1
	
	};
	int b_cube[] = {5,-5,-5,
                        5,-5,5,
                        -5,-5,5,
                        -5,-5,-5,
                        5,5,-5,
                        5,5,5,
                        -5,5,5,
                        -5,5,-5

        };



	int p;

	//draw cube points
	for (p=0; p<count; p++)
	{
	
		CNFGColor( 0xffff00ff );
		float point[3]; //create  an empty point

		/*point[0] = b_cube[p*3]; 	//set x y and z of empty point to cube points
		point[1] = b_cube[p*3 + 1];
		point[2] = b_cube[p*3 + 2];
		*/
		point[0] = vertices[p].x* scale;
		point[1] = vertices[p].y* scale;
		point[2] = vertices[p].z* scale;

		tdFinalPoint(point,point);
		CNFGTackPixel( point[0], point[1]);
		/*
		float point2[3];
		point2[0] = b_cube[p*3+3];
		point2[1] = b_cube[p*3+4];
		point2[2] = b_cube[p*3+5];
		//CNFGTackSegment( x1,       y1,        x2,        y2);
		CNFGTackSegment( point2[1], point2[0], point[1], point[0]);
		//CNFGTackSegment( point2[0], point2[1], point[0], point[1]);
		//CNFGTackSegment takes x1, y1, x2, y2
		//1->2 -> 3 -> 4 -> 5 ->...8 ->1
		//
		*/

	}
	//int j;	
	//for (j = 0; j <4; j++) {
        //	CNFGColor( 0xffff00ff );
	//    	CNFGTackSegment(5, 50, -5, -50);

	//}	


	//a_cube * 2;
	//printf(a_cube);
	
	//CNFGColor( 0xffff00ff );

	//CNFGTackRectangle( 50, 100, 350, 300);
	//CNFGTackPixel(5,5);
	//CNFGTackPixel(10,10);
	//CNFGTackPixel(15,15);
	//CNFGTackPixel(20,20);

}

void LoadImg() {
    //load the image and added include statement of stb_image.h
    int width, height, channels;
    image = stbi_load("/home/alex/Documents/old_documents/Book_recs/coding/rawdrawandroid/rawdraw/plainrawdraw/imgs/angryaang.png", &width, &height, &channels, 4);
    if (image == NULL) {
	printf("Failed to load image: %s \n", stbi_failure_reason());
    }    

    //convert image into raw format
    raw_image_data = malloc(width*height*sizeof(unsigned int));
    for (int y = 0; y < height; y++) {
	    for (int x = 0; x < width; x++) {
		    int index = (y*width+x) * channels;
		    unsigned char r = image[index];
		    unsigned char g = image[index+1];
		    unsigned char b = image[index+2];
		    unsigned char a = (channels == 4) ? image[index + 3] : 255;
		    raw_image_data[y* width + x] = (r << 24) | (g << 16) | (b << 8) | a;
 	    }
    }

   CNFGBlitImage(raw_image_data, 600,300, width, height); 
	
   //stbi_image_free(image);
   //free(raw_image_data);

}

void LoadObj() {
    //printf("test");
    // Creates a file "demo_file"
    // with file access as write mode
    FILE *file = fopen("objs/dragon.obj", "r");
    //FILE *file = fopen("output.txt", "w");
    if (file == NULL) {
	//idk y but it gets an error
    	printf("error\n");
    } else {

	//Vertex *vertices = NULL;
	size_t capacity = 0;
	char buff[1024];
	while (fgets(buff, sizeof(buff), file)) {
		if (buff[0] == '#' ) {
			continue;
		}
		if (buff[0] == 'v' && buff[1] == ' '){
			//printf("%f",count);
			if (count >= capacity) {
				capacity = (capacity == 0) ? 8 : capacity * 2;
				vertices = realloc(vertices, capacity * sizeof(Vertex));
				if (!vertices) {
					perror("Failed to allocate memory");
					fclose(file);
					//return 1;	
				}
				//vertices = temp;
				//capacity = new_capacity;

			}
			//stbi_image_free(image);
                        //free(raw_image_data);

			Vertex v;
			if (sscanf(buff, "v %f %f %f", &v.x, &v.y, &v.z) == 3) {
				if (count >= capacity) {
					fprintf(stderr, "internal error: count exceeds capacity");
					exit(1);
				}
				vertices[count++] = v;
			}
		}
	}
	
        fclose(file);
	

    }    
}

void DrawHeightmap() {
	int x, y;
        float fdt = ((iframeno++)%(360*10))/10.0;
        float eye[3] = { (float)sin(fdt*(3.14159/180.0))*1, (float)cos(fdt*(3.14159/180.0))*1, 1 };
        float at[3] = { 0,0, 0 };
        float up[3] = { 0,0, 1 };

	//td stuff is in ...3D.c
        tdSetViewport( -1, -1, 1, 1, screenx, screeny );

        tdMode( tdPROJECTION );
        tdIdentity( gSMatrix );
        tdPerspective( 40, ((float)screenx)/((float)screeny), .1, 200., gSMatrix );

        tdMode( tdMODELVIEW );
        tdIdentity( gSMatrix );
        tdTranslate( gSMatrix, 0, 0, -40 );
        tdLookAt( gSMatrix, eye, at, up );

	//draw the grid
	for( x = 0; x < HMX-1; x++ )
        for( y = 0; y < HMY-1; y++ )
        {
                float tx = x;//-HMX/2;//each point minus width over two, centers it
                float ty = y;//-HMY/2;

                float point[3];

                point[0] = tx;
	       	point[1] = ty;
	       	point[2] = Heightmap[(x)+(y)*HMX];

		//td_ methods are in CHFG3D.c
                tdFinalPoint( point, point );//in,out
					 //Where the point becomes not screen space

		CNFGColor(0x00FF00FF);
		//TackPixel are in ...Functions.c
		CNFGTackPixel( point[0], point[1]);
	}
}



int main() {
	int x,y;
	LoadObj();
        //LoadImg();
	CNFGSetup( "mysimple", 1024, 768);
	
	ClearCanvas(0x000000ff);    // clear to black canvas
			
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	glOrtho(0, 1024, 768, 0, -1, 1);
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();

	glEnable(GL_TEXTURE_2D);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	//FontInit("fonts/Roboto-Regular.ttf",48); if using need to change makefile

	for( x = 0; x < HMX; x++ )
        for( y = 0; y < HMY; y++ )
        {
                Heightmap[x+y*HMX] = tdPerlin2D( x, y )*14.;
		//Heightmap[x+y*HMX] = 1;
        }
	
	while(1) {
		CNFGBGColor = 0x000080ff;
		short w, h;
		CNFGClearFrame();
		CNFGHandleInput();
		CNFGGetDimensions( &w, &h );
		CNFGColor( 0xFFFFFFFF );
                CNFGGetDimensions( &screenx, &screeny );	
		//mesh in background
		//DrawHeightmap();
		//DrawSquare();
		//DrawCube();
		//DrawSquare2();
		DrawPalette();
		
		CNFGBlitImage(Canvas, 0, 0, CANVAS_W, CANVAS_H);
		//LoadImg();
		CNFGColor (0xffffffff);
		CNFGPenX = 50;
		CNFGPenY = 50;
		//CNFGDrawText("3D .obj on the scene working great!", 6);
		//CNFGPenX = 50;
		//CNFGPenY = 200;
		//CNFGDrawText("img working, font working!",6);
		

		//CNFGDrawBox( 40, 500, 60, 700);


		CNFGPenX = 100;
		CNFGPenY = 100;
		const char text = (char)(((iframeno)%(360*10))/10.0);
		//CNFGDrawText(&text, 6);
		glColor3f(1,1,1);
		//printf("drawing text\n");
		//CNFGColor(0xffffffff);
		//CNFGTackSegment(100,100,200,200);
                //DebugDrawThing();
		//DebugDrawAtlas();
		CNFGColor(0xff0000ff);
		//CNFGTackSegment(0,200,1024,200);



		//FontDrawText("Hello World!",200,200,3.0f);

	        //CNFGDrawText(iframeno, 6);	
		// If you want to run raw OpenGL calls here, the GL context exists.
        	// Example: a simple glClear (CNFG already cleared but demonstrating access)
        	#ifdef __GNUC__
        	// Note: If you want to call other GL functions you may need to load
       		// them (chew.h or a loader) depending on platform.
        	#include <GL/gl.h>
        	glViewport(0,0,w,h); // set viewport to current window size
        	// (do NOT call glClear(GL_COLOR_BUFFER_BIT) here unless you know
        	// how it interacts with CNFG's backend - CNFGClearFrame already did clearing)
        	#endif

		/*
		glBegin(GL_QUADS);
		glColor3f(1,0,0); // red
		glVertex2f(100,100);
		glVertex2f(100,200);
		glVertex2f(200,200);
		glVertex2f(200,100);
		glEnd();
		*/

		CNFGSwapBuffers();
	}
	
	free(vertices);
	stbi_image_free(image);
	free(raw_image_data);


}
