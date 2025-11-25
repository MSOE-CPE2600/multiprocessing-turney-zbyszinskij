/// 
//  mandel.c
//  Based on example code found here:
//  https://users.cs.fiu.edu/~cpoellab/teaching/cop4610_fall22/project3.html
//
//  Converted to use jpg instead of BMP and other minor changes
//  
///
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <math.h>
#include <sys/wait.h>
#include <pthread.h>
#include "jpegrw.h"

// local routines
static int iteration_to_color( int i, int max );
static int iterations_at_point( double x, double y, int max );
static void compute_image( imgRawImage *img, double xmin, double xmax,
							double ymin, double ymax, int max, int threads);
static void* thread_compute_rows(void* args);
static void show_help();


// Struct to hold parameters passed to each thread function
typedef struct thread_args {
	imgRawImage* img;
	double xmin;
	double xmax;
	double ymin;
	double ymax;
	int max;
	int start_row; // The starting row for this thread
	int end_row;   // The row after the last row for this thread
} thread_args_t;


int main( int argc, char *argv[] )
{
	char c;

	// These are the default configuration values used
	// if no command line arguments are given.
	const char *outfile = "mandel%d.jpg";
	double xcenter = 0;
	double ycenter = 0;
	double xscale = 4;
	double yscale = 0; // calc later
	int    image_width = 1000;
	int    image_height = 1000;
	int    max = 1000;
    int children = 1;
	int threads = 1;

	// For each command line argument given,
	// override the appropriate configuration value.

	while((c = getopt(argc,argv,"x:y:s:W:H:m:o:p:t:h"))!=-1) {
		switch(c) 
		{
			case 'x':
				xcenter = atof(optarg);
				break;
			case 'y':
				ycenter = atof(optarg);
				break;
			case 's':
				xscale = atof(optarg);
				break;
			case 'W':
				image_width = atoi(optarg);
				break;
			case 'H':
				image_height = atoi(optarg);
				break;
			case 'm':
				max = atoi(optarg);
				break;
			case 'h':
				show_help();
				exit(1);
				break;
            case 'p':
                children = atoi(optarg);
                break;
			case 't':
				threads = atoi(optarg);
				if (threads > 20){
					printf("Can only support a maximum of 20 threads\nSetting thread count to 20\n");
					threads = 20;
				}

				if(threads < 1){
					printf("Can only support a minimum of 1 thread\nSetting thread count to 1\n");
					threads = 1;
				}
				break;
		}
	}
    double scaler = xscale / 50;
	int work = ceil(50.0 / children);
    for(int i = 0; i < children; i++){

        int fork_int = fork();

		xscale += scaler;

		int work_start = i * work;
		int work_end = (i + 1) * work;
        
		if(fork_int == 0){
			
			for(int s = work_start; s < work_end; s++){

				if(s >= 50){
					exit(0);
				}

				char child_out[50];

				sprintf(child_out, outfile, s);

				// Calculate y scale based on x scale (settable) and image sizes in X and Y (settable)
				yscale = xscale / image_width * image_height;

				// Display the configuration of the image.
				printf("mandel: x=%lf y=%lf xscale=%lf yscale=%1f max=%d outfile=%s\n",xcenter,ycenter,xscale,yscale,max,child_out);

				// Create a raw image of the appropriate size.
				imgRawImage* img = initRawImage(image_width,image_height);

				// Fill it with a black
				setImageCOLOR(img,0);

				// Compute the Mandelbrot image
				compute_image(img,xcenter-xscale/2,xcenter+xscale/2,ycenter-yscale/2,ycenter+yscale/2,max,threads);

				// Save the image in the stated file.
				storeJpegImageFile(img,child_out);

				// free the mallocs
				freeRawImage(img);

			}

			exit(0);

        }

		wait(NULL);

    }

	return 0;

}

//Function to be executed by threads
static void* thread_compute_rows(void* args) {
	thread_args_t* t_args = (thread_args_t*) args;

	imgRawImage* img = t_args->img;
	double xmin = t_args->xmin;
	double xmax = t_args->xmax;
	double ymin = t_args->ymin;
	double ymax = t_args->ymax;
	int max = t_args->max;
	int start_row = t_args->start_row;
	int end_row = t_args->end_row;

	int width = img->width;
	int height = img->height;
	
	// For every pixel in the assigned rows...
	for(int j = start_row; j < end_row; j++) {

		for(int i = 0; i < width; i++) {

			// Determine the point in x,y space for that pixel.
			double x = xmin + i*(xmax-xmin)/width;
			double y = ymin + j*(ymax-ymin)/height;

			// Compute the iterations at that point.
			int iters = iterations_at_point(x,y,max);

			// Set the pixel in the bitmap.
			setPixelCOLOR(img,i,j,iteration_to_color(iters,max));
		}
	}
	
	// Free the argument struct allocated in compute_image
	free(t_args);

	return NULL;
}


/*
Return the number of iterations at point x, y
in the Mandelbrot space, up to a maximum of max.
*/

int iterations_at_point( double x, double y, int max )
{
	double x0 = x;
	double y0 = y;

	int iter = 0;

	while( (x*x + y*y <= 4) && iter < max ) {

		double xt = x*x - y*y + x0;
		double yt = 2*x*y + y0;

		x = xt;
		y = yt;

		iter++;
	}

	return iter;
    
}

/*
Compute an entire Mandelbrot image, writing each point to the given bitmap.
Scale the image to the range (xmin-xmax,ymin-ymax), limiting iterations to "max"
*/

void compute_image(imgRawImage* img, double xmin, double xmax, double ymin, double ymax, int max, int threads){

	int height = img->height;
	
	// If only 1 thread is requested, run sequentially
	if (threads == 1) {

		for(int j=0;j<height;j++) {

			for(int i=0;i<img->width;i++) {

				// Determine the point in x,y space for that pixel.
				double x = xmin + i*(xmax-xmin)/img->width;
				double y = ymin + j*(ymax-ymin)/height;

				// Compute the iterations at that point.
				int iters = iterations_at_point(x,y,max);

				// Set the pixel in the bitmap.
				setPixelCOLOR(img,i,j,iteration_to_color(iters,max));
			}
		}

		return;
	}

	// Calculate the number of rows each thread will handle and distribute any that remain
	int rows_per_thread = height / threads;
	int extra_rows = height % threads;
	
	pthread_t* tids = (pthread_t*) malloc(sizeof(pthread_t) * threads);
	
	int current_row = 0;

	for(int k = 0; k < threads; k++) {
		
		int work_rows = rows_per_thread + (k < extra_rows ? 1 : 0);
		
		// Set up the argument struct for the current thread
		thread_args_t* t_args = (thread_args_t*) malloc(sizeof(thread_args_t));
		
		t_args->img = img;
		t_args->xmin = xmin;
		t_args->xmax = xmax;
		t_args->ymin = ymin;
		t_args->ymax = ymax;
		t_args->max = max;
		
		t_args->start_row = current_row;
		t_args->end_row = current_row + work_rows;
		
		current_row += work_rows;

		// Create the thread and start execution
		if (pthread_create(&tids[k], NULL, thread_compute_rows, t_args) != 0) {
			perror("Thread creation failed");
		}
	}
	
	// Wait for all worker threads to complete
	for(int k = 0; k < threads; k++) {
		pthread_join(tids[k], NULL);
	}
	
	free(tids);
}


/*
Convert a iteration number to a color.
Here, we just scale to gray with a maximum of imax.
Modify this function to make more interesting colors.
*/

int iteration_to_color( int iters, int max )
{
	if (iters == max) {
		return 0x000000;
	}
	
	int r = 0, g = 0, b = 0;
	
	if (iters > 0) {
		r = (iters * 9) % 256;
		g = (iters * 3) % 256;
		b = (iters * 5) % 256;
	}
	
	if (iters < 50) {
		r = (iters * 10) % 256;
		g = (iters * 20) % 256;
		b = (iters * 5) % 256;
	}

	int color = (r << 16) | (g << 8) | b;
	return color;
}


// Show help message
void show_help()
{
	printf("Use: mandel [options]\n");
	printf("Where options are:\n");
	printf("-m <max>    The maximum number of iterations per point. (default=1000)\n");
	printf("-x <coord>  X coordinate of image center point. (default=0)\n");
	printf("-y <coord>  Y coordinate of image center point. (default=0)\n");
	printf("-s <scale>  Scale of the image in Mandlebrot coordinates (X-axis). (default=4)\n");
	printf("-W <pixels> Width of the image in pixels. (default=1000)\n");
	printf("-H <pixels> Height of the image in pixels. (default=1000)\n");
	printf("-o <file>   Set output file. (default=mandel.bmp)\n");
	printf("-p <processes> Number of child processes to make the images\n");
	printf("-t <threads> Number of threads being used to make the images");
	printf("-h          Show this help text.\n");
	printf("\nSome examples are:\n");
	printf("mandel -x -0.5 -y -0.5 -s 0.2\n");
	printf("mandel -x -.38 -y -.665 -s .05 -m 100\n");
	printf("mandel -x 0.286932 -y 0.014287 -s .0005 -m 1000\n\n");
}
