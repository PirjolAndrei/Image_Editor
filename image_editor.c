//Pirjol-Comanescu Andrei, 314CA
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <unistd.h>
#include <limits.h>
#include <time.h>

typedef double d;

const int command_length = 100;

d min(int a, int b)
{
	if (a < b)
		return a;
	return b;
}

d max(int a, int b)
{
	if (a > b)
		return a;
	return b;
}

int manual_ceil(d x)
{
	int result = (int)x;

	if (x > 0 && x != result) {
		result++;
	}

	return result;
}

typedef struct color {
	int r, g, b;
} color;

typedef struct image {
	int width, height;
	int max_value;
	color **pixels;
	int is_color;
	int is_binary; //tells me if I'm working with binary or ascii
} image;

typedef struct point {
	int x, y;
} point;

typedef struct selection {
	struct point p1, p2;
} selection;

color **allocate_color_matrix(int height, int width)
{
	color **matrix = malloc(height * sizeof(color *));
	for (int i = 0; i < height; i++) {
		matrix[i] = malloc(width * sizeof(color));
	}
	return matrix;
}

void free_image(struct image *img)
{
	if (img->pixels) {
		for (int i = 0; i < img->height; i++) {
			free(img->pixels[i]);
		}
		free(img->pixels);
		img->pixels = NULL;
	}
}

void read_(FILE *file, color **pixels, int height, int width, int isc, int isb)
{
	if (isb) {
		unsigned char byte;

		for (int i = 0; i < height; i++) {
			for (int j = 0; j < width; j++) {
				if (isc) {
					fread(&byte, sizeof(unsigned char), 1, file);
					pixels[i][j].r = byte;
					fread(&byte, sizeof(unsigned char), 1, file);
					pixels[i][j].g = byte;
					fread(&byte, sizeof(unsigned char), 1, file);
					pixels[i][j].b = byte;
				} else {
					fread(&byte, sizeof(unsigned char), 1, file);
					pixels[i][j].r = byte;
					}
			}
		}
	} else {
		for (int i = 0; i < height; i++) {
			for (int j = 0; j < width; j++) {
				if (isc) {
					fscanf(file, "%d ", &pixels[i][j].r);
					fscanf(file, "%d ", &pixels[i][j].g);
					fscanf(file, "%d", &pixels[i][j].b);
				} else {
					fscanf(file, "%d", &pixels[i][j].r);
					}
			}
		}
		}
}

void load_image(char *filename, struct image *img)
{
	free_image(img);

	if (filename[strlen(filename) - 1] == '\n')
		filename[strlen(filename) - 1] = '\0';

	FILE *file = fopen(filename, "rb");

	if (!file) {
		printf("Failed to load %s\n", filename);
		return;
	}

	char format[15];

	fscanf(file, "%s", format);
	if (strstr(format, "P2")) {
		img->is_color = 0;
		img->is_binary = 0;
	} else if (strstr(format, "P3")) {
		img->is_color = 1;
		img->is_binary = 0;
		} else if (strstr(format, "P5")) {
			img->is_color = 0;
			img->is_binary = 1;
		} else if (strcmp(format, "P6") == 0) {
			img->is_color = 1;
			img->is_binary = 1;
		} else {
			fclose(file);
			printf("Unsupported file format.\n");
			return;
			}

	fscanf(file, "%d %d", &img->width, &img->height);
	fscanf(file, "%d\n", &img->max_value);
	img->pixels = (color **)allocate_color_matrix(img->height, img->width);

	int isc = img->is_color, isb = img->is_binary;
	read_(file, img->pixels, img->height, img->width, isc, isb);

	fclose(file);
	printf("Loaded %s\n", filename);
}

void sel_area(image *img, selection *sel, point p1, struct point p2, int is_all)
{
	if (p1.x > p2.x) {
		int aux = p1.x;
		p1.x = p2.x;
		p2.x = aux;
	}
	if (p1.y > p2.y) {
		int aux = p1.y;
		p1.y = p2.y;
		p2.y = aux;
	}

	if (p1.x < 0 || p1.y < 0 || p2.x > img->width || p2.y > img->height) {
		printf("Invalid set of coordinates\n");
		return;
	}

	if (p1.x == p2.x || p1.y == p2.y) {
		printf("Invalid set of coordinates\n");
		return;
	}

	sel->p1 = p1;
	sel->p2 = p2;

	if (is_all)
		printf("Selected ALL\n");
	else
		printf("Selected %d %d %d %d\n", p1.x, p1.y, p2.x, p2.y);
}

void crop_image(struct image *img, struct point p1, struct point p2)
{
	if (!img || !img->pixels) {
		printf("No image loaded\n");
		return;
	}

	if (p1.x < 0 || p1.y < 0 || p2.x > img->width || p2.y > img->height) {
		printf("Image cropped\n");
		return;
	}

	int new_height = p2.y - p1.y, new_width = p2.x - p1.x;

		color **new_pixels = allocate_color_matrix(new_height, new_width);

		if (img->is_color) {
			for (int i = 0; i < new_height; i++) {
				for (int j = 0; j < new_width; j++) {
					new_pixels[i][j] = img->pixels[p1.y + i][p1.x + j];
				}
			}

			free_image(img);
			img->pixels = new_pixels;
	} else {
		for (int i = 0; i < new_height; i++) {
			for (int j = 0; j < new_width; j++) {
				new_pixels[i][j].r = img->pixels[p1.y + i][p1.x + j].r;
			}
		}

		free_image(img);
		img->pixels = (color **)new_pixels;
	}

	img->width = new_width;
	img->height = new_height;

	printf("Image cropped\n");
}

void write_(FILE *file, color **pixels, int height, int width, int isc, int asc)
{
	if (isc) {
		color **color_pixels = (color **)pixels;
		for (int i = 0; i < height; i++) {
			for (int j = 0; j < width; j++) {
				if (asc) {
					fprintf(file, "%d %d %d ",
							color_pixels[i][j].r,
							color_pixels[i][j].g,
							color_pixels[i][j].b);
				} else {
					unsigned char red = (unsigned char)color_pixels[i][j].r;
					unsigned char green = (unsigned char)color_pixels[i][j].g;
					unsigned char blue = (unsigned char)color_pixels[i][j].b;
					fwrite(&red, sizeof(unsigned char), 1, file);
					fwrite(&green, sizeof(unsigned char), 1, file);
					fwrite(&blue, sizeof(unsigned char), 1, file);
				}
			}
			if (asc)
				fprintf(file, "\n");
		}
	} else {
		color **gray_pixels = (color **)pixels;
		for (int i = 0; i < height; i++) {
			for (int j = 0; j < width; j++) {
				if (asc) {
					fprintf(file, "%d ", gray_pixels[i][j].r);
				} else {
					unsigned char value = (unsigned char)gray_pixels[i][j].r;
					fwrite(&value, sizeof(unsigned char), 1, file);
				}
			}
			if (asc) {
				fprintf(file, "\n");
			}
		}
	}
}

void save_image(char *filename, const struct image *img, int ascii)
{
	if (filename[strlen(filename) - 1] == '\n')
		filename[strlen(filename) - 1] = '\0';

	FILE *file = fopen(filename, "w");

	if (!file) {
		printf("No image loaded.");
		return;
	}

	if (img->is_color) {
		if (ascii) {
			fprintf(file, "P3\n");
		} else {
			fprintf(file, "P6\n");
		}
	} else {
		if (ascii) {
			fprintf(file, "P2\n");
			} else {
				fprintf(file, "P5\n");
				}
				}

	fprintf(file, "%d %d\n", img->width, img->height);

	if (img->max_value > 1)
		fprintf(file, "%d\n", img->max_value);
	int isc = img->is_color;

	write_(file, img->pixels, img->height, img->width, isc, ascii);

	fclose(file);
	printf("Saved %s\n", filename);
}

int is_square(struct selection sel)
{
	if (sel.p2.x - sel.p1.x != sel.p2.y - sel.p1.y)
		return 0;
	return 1;
}

color **r90(color **matrix, int *height, int *width, int is_color)
{
	color **rotated = malloc(*width * sizeof(color *));
	for (int i = 0; i < *width; i++) {
		rotated[i] = malloc(*height * sizeof(color));
	}

	for (int i = 0; i < *height; i++) {
		for (int j = 0; j < *width; j++) {
			if (is_color) {
				rotated[j][*height - i - 1] = matrix[i][j];
			} else {
				rotated[j][*height - i - 1].r = matrix[i][j].r;
				rotated[j][*height - i - 1].g = 0;
				rotated[j][*height - i - 1].b = 0;
				}
		}
	}

	int aux = *height;
	*height = *width;
	*width = aux;

	return rotated;
}

color **r180(color **matrix, int *height, int *width, int is_color)
{
	int new_height = *height;
	int new_width = *width;

	color **rotated = allocate_color_matrix(new_height, new_width);

		for (int i = 0; i < *height; i++) {
			for (int j = 0; j < *width; j++) {
				if (is_color) {
					rotated[*height - 1 - i][*width - 1 - j] = matrix[i][j];
				} else {
					rotated[*height - 1 - i][*width - 1 - j].r = matrix[i][j].r;
					rotated[*height - 1 - i][*width - 1 - j].g = 0;
					rotated[*height - 1 - i][*width - 1 - j].b = 0;
					}
			}
		}

	return rotated;
}

color **r270(color **matrix, int *height, int *width, int is_color)
{
	int new_height = *width;
	int new_width = *height;

	color **rotated = allocate_color_matrix(new_height, new_width);

	for (int i = 0; i < *height; i++) {
		for (int j = 0; j < *width; j++) {
			if (is_color) {
				rotated[new_height - 1 - j][i] = matrix[i][j];
			} else {
				rotated[new_height - 1 - j][i].r = matrix[i][j].r;
				rotated[new_height - 1 - j][i].g = 0;
				rotated[new_height - 1 - j][i].b = 0;
				}
		}
	}

	*height = new_height;
	*width = new_width;
	return rotated;
}

int normalize_angle(int angle)
{
	if (angle < 0) {
		angle += 360;
	}

	while (angle >= 360) {
		angle -= 360;
	}

	return angle;
}

void rotate_img(struct image *img, struct selection sel, int angle)
{
	int isc = img->is_color;

	if (angle && angle != 90 && angle != -90 && angle != 180 && angle != -180 &&
		angle != 270 && angle != -270 && angle != 360 && angle != -360) {
		printf("Unsupported rotation angle\n");
		return;
	}

	int width = sel.p2.x - sel.p1.x;
	int height = sel.p2.y - sel.p1.y;

	int n = img->height, m = img->width;
	point p = sel.p1, q = sel.p2;
	if (p.x < 0 || p.y < 0 || q.x > m || q.y > n || width <= 0 || height <= 0 ||
		(width == img->width && height == img->height)) {
		int original_angle = angle;
		angle = normalize_angle(angle);
		color **temp = NULL;
		int old_height = img->height;
		if (angle == 90) {
			temp = r90(img->pixels, &img->height, &img->width, isc);
		} else if (angle == 180) {
			temp = r180(img->pixels, &img->height, &img->width, isc);
		} else if (angle == 270) {
			temp = r270(img->pixels, &img->height, &img->width, isc);
		}
		if (temp) {
			for (int i = 0; i < old_height; i++) {
				free(img->pixels[i]);
			}
			free(img->pixels);
			img->pixels = temp;
		}
		printf("Rotated %d\n", original_angle);
		return;
	}

	if (width != height) {
		printf("The selection must be square\n");
		return;
	}

	int original_angle = angle;
	angle = normalize_angle(angle);

	int rotations = angle / 90;

	color **submatrix = malloc(height * sizeof(color *));
	for (int i = 0; i < height; i++) {
		submatrix[i] = malloc(width * sizeof(color));
	}
	for (int i = 0; i < height; i++) {
		for (int j = 0; j < width; j++) {
			submatrix[i][j] = img->pixels[sel.p1.y + i][sel.p1.x + j];
		}
	}
	for (int r = 0; r < rotations; r++) {
		int old_height = height;
		color **temp = r90(submatrix, &height, &width, img->is_color);
		if (temp) {
			for (int i = 0; i < old_height; i++)
				free(submatrix[i]);
			free(submatrix);
			submatrix = temp;
		}
	}
	for (int i = 0; i < height; i++) {
		for (int j = 0; j < width; j++) {
			img->pixels[sel.p1.y + i][sel.p1.x + j] = submatrix[i][j];
		}
	}
	for (int i = 0; i < height; i++) {
		free(submatrix[i]);
	}
	free(submatrix);

	printf("Rotated %d\n", original_angle);
}

void histogram(const struct image *img, int num_bins, int max_stars)
{
	if (img->is_color) {
		printf("Black and white image needed\n");
		return;
	}

	int *bins = (int *)calloc(num_bins, sizeof(int));

	if (!bins) {
		printf("Memory allocation failed\n");
		return;
	}

	d result = manual_ceil(1.0 * img->max_value / num_bins);
	int bin_size = result;

	for (int i = 0; i < img->height; i++) {
		for (int j = 0; j < img->width; j++) {
			int grayscale_value = img->pixels[i][j].r;
			int bin_index = grayscale_value / bin_size;

			if (bin_index >= num_bins) {
				bin_index = num_bins - 1;
			}
			bins[bin_index]++;
		}
	}

	int max_frequency = 0;
	for (int i = 0; i < num_bins; i++) {
		if (bins[i] > max_frequency) {
			max_frequency = bins[i];
		}
	}

	for (int i = 0; i < num_bins; i++) {
		int num_stars = (int)(((d)bins[i] / max_frequency) * max_stars);
		printf("%d\t|\t", num_stars);
		for (int j = 0; j < num_stars; j++) {
			printf("*");
		}
		printf("\n");
	}

	free(bins);
}

void equalize(struct image *img)
{
	if (img->is_color) {
		printf("Black and white image needed\n");
		return;
	}

	d hist[256] = {0};
	d cumulative_hist[256] = {0};
	int total_pixels = img->width * img->height;
	d area = total_pixels;

	for (int i = 0; i < img->height; i++) {
		for (int j = 0; j < img->width; j++) {
			hist[img->pixels[i][j].r]++;
		}
	}

	cumulative_hist[0] = hist[0];
	for (int i = 1; i < 256; i++) {
		cumulative_hist[i] = cumulative_hist[i - 1] + hist[i];
	}

	for (int i = 0; i < img->height; i++) {
		for (int j = 0; j < img->width; j++) {
			int old_pixel_value = img->pixels[i][j].r;
			d new_value = (cumulative_hist[old_pixel_value] * 255.0) / area;

			new_value = max(0.0, min(255.0, new_value));
			img->pixels[i][j].r = (int)round(new_value);
			img->pixels[i][j].g = img->pixels[i][j].r;
			img->pixels[i][j].b = img->pixels[i][j].r;

		}
	}

	printf("Equalize done\n");
}

d clamp_value(d value, int min_val, int max_val)
{
	if (value < min_val)
		return min_val;
	if (value > max_val)
		return max_val;
	return value;
}

void clamp(color **matrix, int height, int width, int max_value)
{
	for (int i = 0; i < height; i++) {
		for (int j = 0; j < width; j++) {
			clamp_value(matrix[i][j].r, 0, max_value);
			clamp_value(matrix[i][j].g, 0, max_value);
			clamp_value(matrix[i][j].b, 0, max_value);
		}
	}
}

color **apply_kernel(struct image *img, d ker[3][3], d f, struct selection sel)
{
	color **new_pixels = allocate_color_matrix(img->height, img->width);

	for (int i = 0; i < img->height; i++) {
		for (int j = 0; j < img->width; j++) {
			new_pixels[i][j] = img->pixels[i][j];
		}
	}
	for (int i = sel.p1.y; i < sel.p2.y; i++) {
		for (int j = sel.p1.x; j < sel.p2.x; j++) {
			if (!i || !j || i == img->height - 1 || j == img->width - 1) {
				continue;
			} else {
				d sum_red = 0, sum_green = 0, sum_blue = 0;

				for (int ki = 0; ki < 3; ki++) {
					for (int kj = 0; kj < 3; kj++) {
						d red_pixel = img->pixels[i + ki - 1][j + kj - 1].r;
						sum_red += ker[ki][kj] * red_pixel;
						d green_pixel = img->pixels[i + ki - 1][j + kj - 1].g;
						sum_green += ker[ki][kj] * green_pixel;
						d blue_pixel = img->pixels[i + ki - 1][j + kj - 1].b;
						sum_blue += ker[ki][kj] * blue_pixel;
					}
				}

				sum_red = round(sum_red / f);
				sum_green = round(sum_green / f);
				sum_blue = round(sum_blue / f);

				sum_red = clamp_value(sum_red, 0, img->max_value);
				sum_green = clamp_value(sum_green, 0, img->max_value);
				sum_blue = clamp_value(sum_blue, 0, img->max_value);

				new_pixels[i][j].r = sum_red;
				new_pixels[i][j].g = sum_green;
				new_pixels[i][j].b = sum_blue;
			}
		}
	}

	return new_pixels;
}

void apply_filter(struct image *img, struct selection sel, char *filter)
{
	if (filter[strlen(filter) - 1] == '\n')
		filter[strlen(filter) - 1] = '\0';
	d edge[3][3] = {
		{-1, -1, -1},
		{-1, 8, -1},
		{-1, -1, -1}
	};

	d sharpen[3][3] = {
		{0, -1, 0},
		{-1, 5, -1},
		{0, -1, 0}
	};

	d blur[3][3] = {
		{1, 1, 1},
		{1, 1, 1},
		{1, 1, 1}
	};

	d gauss_blur[3][3] = {
		{1.0, 2.0, 1.0},
		{2.0, 4.0, 2.0},
		{1.0, 2.0, 1.0}
	};

	if (!img->is_color) {
		printf("Easy, Charlie Chaplin\n");
		return;
	}
	color **new_pixels;
	if (strstr(filter, "EDGE")) {
		new_pixels = apply_kernel(img, edge, 1, sel);
		clamp(img->pixels, img->height, img->width, img->max_value);
	} else if (strstr(filter, "BLUR") && !strstr(filter, "GAUSSIAN_BLUR")) {
		new_pixels = apply_kernel(img, blur, 9, sel);
	} else if (strstr(filter, "SHARPEN")) {
		new_pixels = apply_kernel(img, sharpen, 1, sel);
	} else if (strstr(filter, "GAUSSIAN_BLUR")) {
		new_pixels = apply_kernel(img, gauss_blur, 16, sel);
	} else {
		printf("APPLY parameter invalid\n");
		return;
	}

	free_image(img);
	img->pixels = new_pixels;

	printf("APPLY %s done\n", filter);
}

void handle_load(char *command, struct image *img, struct selection *sel)
{
	char *filename = strtok(command, " ");
	filename = strtok(NULL, " ");

	if (filename) {
		load_image(filename, img);
		sel->p1.x = 0;
		sel->p1.y = 0;
		sel->p2.x = img->width;
		sel->p2.y = img->height;
	}
}

void handle_select(char *command, struct image *img, struct selection *sel)
{
	if (!img->pixels) {
		printf("No image loaded\n");
		return;
	}

	struct point p1, p2;
	char *token1 = strtok(command, " ");
	token1 = strtok(NULL, " ");
	char *token2 = strtok(NULL, " ");
	char *token3 = strtok(NULL, " ");
	char *token4 = strtok(NULL, " ");

	if (token1 && token2 && token3 && token4 &&
		sscanf(token1, "%d", &p1.x) == 1 &&
		sscanf(token2, "%d", &p1.y) == 1 &&
		sscanf(token3, "%d", &p2.x) == 1 &&
		sscanf(token4, "%d", &p2.y) == 1) {
		sel_area(img, sel, p1, p2, 0);
	} else {
		printf("Invalid command\n");
	}
}

void handle_select_all(struct image *img, struct selection *sel)
{
	if (!img->pixels) {
		printf("No image loaded\n");
		return;
	}

	struct point p1 = {0, 0};
	struct point p2 = {img->width, img->height};
	sel_area(img, sel, p1, p2, 1);
}

void handle_crop(struct image *img, struct selection *sel)
{
	if (!img->pixels) {
		printf("No image loaded\n");
		return;
	}

	crop_image(img, sel->p1, sel->p2);
	sel->p1.x = 0;
	sel->p1.y = 0;
	sel->p2.x = img->width;
	sel->p2.y = img->height;
}

void handle_save(char *command, struct image *img)
{
	if (!img->pixels) {
		printf("No image loaded\n");
		return;
	}

	char *filename = strtok(command, " ");
	filename = strtok(NULL, " ");
	char *is_ascii = strtok(NULL, " ");
	int ascii = (is_ascii && strstr(is_ascii, "ascii")) ? 1 : 0;

	if (filename) {
		save_image(filename, img, ascii);
	} else {
		printf("No filename provided for SAVE\n");
	}
}

void handle_rotate(char *command, struct image *img, struct selection *sel)
{
	if (!img->pixels) {
		printf("No image loaded\n");
		return;
	}

	char *angle = strtok(command, " ");
	angle = strtok(NULL, " ");
	rotate_img(img, *sel, atoi(angle));
}

void handle_apply(char *command, struct image *img, struct selection *sel)
{
	if (!img->pixels) {
		printf("No image loaded\n");
		return;
	}

	char *filter = strtok(command, " ");
	filter = strtok(NULL, " ");
	if (filter) {
		apply_filter(img, *sel, filter);
	} else {
		printf("Invalid command\n");
	}
}

void handle_histogram(char *command, struct image *img)
{
	if (!img->pixels) {
		printf("No image loaded\n");
		return;
	}

	char *token1 = strtok(command, " ");
	int x, y;

	token1 = strtok(NULL, " ");
	char *token2 = strtok(NULL, " ");
	char *token3 = strtok(NULL, " ");

	if (token1 && token2 && !token3 &&
		sscanf(token1, "%d", &x) == 1 &&
		sscanf(token2, "%d", &y) == 1) {
		histogram(img, y, x);
	} else {
		printf("Invalid command\n");
	}
}

void handle_equalize(struct image *img)
{
	if (!img->pixels) {
		printf("No image loaded\n");
		return;
	}

	equalize(img);
}

int main(void)
{
	char command[command_length];
	struct image img = {0};
	struct selection sel = {{-1, -1}, {-1, -1}};

	while (1) {
		if (!fgets(command, command_length, stdin)) {
			break;
		}

		char og_cmd[command_length];
		strcpy(og_cmd, command);

		if (strstr(og_cmd, "EXIT")) {
			if (!img.pixels) {
				printf("No image loaded\n");
			}
			break;
		}
		if (strstr(og_cmd, "LOAD")) {
			handle_load(command, &img, &sel);
		} else if (strstr(og_cmd, "SELECT") && !strstr(og_cmd, "SELECT ALL")) {
			handle_select(command, &img, &sel);
		} else if (strstr(og_cmd, "SELECT ALL")) {
			handle_select_all(&img, &sel);
		} else if (strstr(og_cmd, "CROP")) {
			handle_crop(&img, &sel);
		} else if (strstr(og_cmd, "SAVE")) {
			handle_save(command, &img);
		} else if (strstr(og_cmd, "ROTATE")) {
			handle_rotate(command, &img, &sel);
		} else if (strstr(og_cmd, "APPLY")) {
			handle_apply(command, &img, &sel);
		} else if (strstr(og_cmd, "HISTOGRAM")) {
			handle_histogram(command, &img);
		} else if (strstr(og_cmd, "EQUALIZE")) {
			handle_equalize(&img);
		} else
			printf("Invalid command\n");
	}

	free_image(&img);
	return 0;
}
