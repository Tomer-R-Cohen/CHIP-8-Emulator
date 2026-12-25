#include "SDL3/SDL_events.h"
#include "SDL3/SDL_pixels.h"
#include "SDL3/SDL_render.h"
#include "SDL3/SDL_video.h"
#include <SDL3/SDL.h>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <stack>

#define WIDTH 1280
#define HEIGHT 640

using namespace std;

auto ds_interval =
	chrono::duration_cast<chrono::steady_clock::duration>(chrono::duration<double>(1.0 / 60));
auto cpu_interval =
	chrono::duration_cast<chrono::steady_clock::duration>(chrono::duration<double>(1.0 / 600));

class Chip8 {
	private:
	uint16_t PC{};
	uint16_t I{};

	array<uint8_t, 4096> memory{};

	array<uint8_t, 16> V{};
	stack<uint16_t> stack;

	uint8_t delay_timer{};
	uint8_t sound_timer{};

	array<uint8_t, 64 * 32> display{};

	chrono::steady_clock::time_point last_ds_tick = chrono::steady_clock::now();

	const bool *keys = SDL_GetKeyboardState(nullptr);

	const std::array<uint8_t, 80> font = {
		0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
		0x20, 0x60, 0x20, 0x20, 0x70, // 1
		0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
		0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
		0x90, 0x90, 0xF0, 0x10, 0x10, // 4
		0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
		0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
		0xF0, 0x10, 0x20, 0x40, 0x40, // 7
		0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
		0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
		0xF0, 0x90, 0xF0, 0x90, 0x90, // A
		0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
		0xF0, 0x80, 0x80, 0x80, 0xF0, // C
		0xE0, 0x90, 0x90, 0x90, 0xE0, // D
		0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
		0xF0, 0x80, 0xF0, 0x80, 0x80  // F
	};

	const array<SDL_Scancode, 16> keymap = {
		SDL_SCANCODE_X, // 0
		SDL_SCANCODE_1, // 1
		SDL_SCANCODE_2, // 2
		SDL_SCANCODE_3, // 3
		SDL_SCANCODE_Q, // 4
		SDL_SCANCODE_W, // 5
		SDL_SCANCODE_E, // 6
		SDL_SCANCODE_A, // 7
		SDL_SCANCODE_S, // 8
		SDL_SCANCODE_D, // 9
		SDL_SCANCODE_Z, // A
		SDL_SCANCODE_C, // B
		SDL_SCANCODE_4, // C
		SDL_SCANCODE_R, // D
		SDL_SCANCODE_F, // E
		SDL_SCANCODE_V	// F
	};

	public:
	void execute_next() {
		uint16_t opcode = (memory[PC] << 8) | memory[PC + 1];
		PC += 2;

		uint8_t n = (opcode & 0xF000) >> 12;
		uint8_t x = (opcode & 0x0F00) >> 8;
		uint8_t y = (opcode & 0x00F0) >> 4;
		uint8_t z = (opcode & 0xF);

		uint8_t yz = opcode & 0x00FF;
		uint16_t xyz = opcode & 0x0FFF;

		switch (n) {
		case 0:
			// 00E0 - clear the display
			if (z == 0) {
				display.fill(0);
				break;
			}
			// 00EE - return from a subroutine
			else if (z == 0xE) {
				PC = stack.top();
				stack.pop();
				break;
			}
			break;
		// 1nnn - jump to location nnn
		case 1:
			PC = xyz;
			break;

		// 2nnn - call subroutine at nnn
		case 2:
			stack.push(PC);
			PC = xyz;
			break;

		// 3xkk - skip next instruction if Vx = kk
		case 3:
			V[x] == yz ? PC += 2 : NULL;
			break;

		// 4xkk - skip next instruction if Vx != kk
		case 4:
			V[x] != yz ? PC += 2 : NULL;
			break;

		// 5xy0 - skip next instruction if Vx = Vy
		case 5:
			V[x] == V[y] ? PC += 2 : NULL;
			break;

		// 6xkk - set Vx = kk
		case 6:
			V[x] = yz;
			break;

		// 8xkk - set Vx = Vx + kk
		case 7:
			V[x] += yz;
			break;

		// perform bitwise operations on Vx and Vy
		case 8:
			switch (z) {
			case 0: // 8xy0
				V[x] = V[y];
				break;

			case 1: // 8xy1
				V[x] = V[x] | V[y];
				break;

			case 2: // 8xy2
				V[x] = V[x] & V[y];
				break;

			case 3: // 8xy3
				V[x] = V[x] ^ V[y];
				break;

			case 4: { // 8xy4
				int temp = V[x] + V[y];
				V[x] = temp;
				V[0xF] = (temp > 0xFF);
				break;
			}

			case 5: // 8xy5
				V[0xF] = (V[x] > V[y]);
				V[x] -= V[y];
				break;

			case 6: // 8xy6
				V[0xF] = 0x1 & V[x];
				V[x] >>= 1;
				break;

			case 7: // 8xy7
				V[0xF] = (V[y] > V[x]);
				V[x] = V[y] - V[x];
				break;

			case 0xE: // 8xyE
				V[0xF] = ((0x80 & V[x]) != 0);
				V[x] <<= 1;
				break;
			}
			break;

		// 9xy0 - skip next instruction if Vx != Vy
		case 9:
			V[x] != V[y] ? PC += 2 : NULL;
			break;

		// Annn - set I = nnn
		case 0xA:
			I = xyz;
			break;

		// Bnnn - jump to location nnn + V0
		case 0xB:
			PC = V[0] + xyz;
			break;

		// Cxkk - Set Vx = random byte AND kk
		case 0xC: {
			int random = rand() % 256;
			V[x] = random & yz;
			break;
		}

		// Dxyn - display n-byte sprite starting at memory location I at (Vx, Vy),
		// set VF = collision
		case 0xD:
			DRW(x, y, z);
			break;

		// Ex9E, ExA1 - skip next instruction if key with the value of Vx is pressed (not pressed)
		case 0xE:
			switch (z) {
			// Ex9E
			case 0xE:
				if (keys[keymap[V[x]]]) {
					PC += 2;
				}
				break;
			// ExA1
			case 1:
				if (!keys[keymap[V[x]]]) {
					PC += 2;
				}
				break;
			}
			break;

		case 0xF:
			switch (yz) {
			// Fx07 - set Vx = delay timer value
			case 0x07:
				V[x] = delay_timer;
				break;

			// Fx0A - wait for a key press, store the value of the key in Vx
			case 0x0A: {
				int is_pressed = 0;
				for (int i = 0; i < 16; i++) {
					if (keys[keymap[i]]) {
						V[x] = i;
						is_pressed = 1;
						break;
					}
				}
				if (!is_pressed) {
					PC -= 2;
				}
				break;
			}

			// Fx15 - set delay timer = Vx
			case 0x15:
				delay_timer = V[x];
				break;

			// Fx15 - set sound timer = Vx
			case 0x18:
				sound_timer = V[x];
				break;

			// Fx15 - set I = I + Vx
			case 0x1E:
				I += V[x];
				break;

			// Fx29 - set I = location of sprite for digit Vx
			case 0x29:
				I = 0x050 + 5 * V[x];
				break;

			// Fx33 - store BCD representation of Vx in memory locations I, I+1, and I+2
			case 0x33:
				memory[I] = V[x] / 100;
				memory[I + 1] = (V[x] / 10) % 10;
				memory[I + 2] = V[x] % 10;
				break;

			// Fx55 - store registers V0 through Vx in memory starting at location I
			case 0x55: {
				int i{};
				while (i <= x) {
					memory[I + i] = V[i];
					i++;
				}
				break;
			}

			// Fx65 - read registers V0 through Vx from memory starting at location I
			case 0x65: {
				int i{};
				while (i <= x) {
					V[i] = memory[I + i];
					i++;
				}
				break;
			}
			}
			break;
		}
	}

	array<uint32_t, 64 * 32> get_display() {
		array<uint32_t, 64 * 32> new_arr;
		copy(display.begin(), display.end(), new_arr.begin());
		return new_arr;
	}

	// init chip8 PC, I, rom and memory with file content and font
	void initChip8(ifstream &file) {
		PC = 0x200;
		I = 0;
		srand(42);

		int i = 0x200;
		int c{};
		while (i < 4096 && (c = file.get()) != EOF) {
			memory[i] = c;
			i++;
		}
		for (int i = 0; i < 80; i++) {
			memory[0x050 + i] = font[i];
		}
	}

	// handle timers related to current timestamp
	void update_timers() {
		chrono::steady_clock::time_point now = chrono::steady_clock::now();
		while (now - last_ds_tick >= ds_interval) {
			last_ds_tick += ds_interval;
			sound_timer > 0 ? sound_timer-- : NULL;
			delay_timer > 0 ? delay_timer-- : NULL;
		}
	}

	private:
	// reads n bytes from memory, starting at the address stored in I. These bytes are then
	// displayed as sprites on screen at coordinates (Vx, Vy). Sprites are XORed onto the
	// existing screen. If this causes any pixels to be erased, VF is set to 1,
	// otherwise it is set to 0. If the sprite is positioned so part of it is outside the
	// coordinates of the display, it wraps around to the opposite side of the screen
	void DRW(uint8_t x, uint8_t y, uint8_t nibble) {
		uint8_t vx = V[x];
		uint8_t vy = V[y];

		V[0xF] = 0;

		for (int i{}; i < nibble; i++) {
			uint8_t data = memory[I + i];

			for (int j{}; j < 8; j++) {
				int change, pos;
				uint8_t lsb = data & 1U;

				pos = (vx + 7 - j) % 64 + ((i + vy) % 32) * 64;
				change = lsb ^ display[pos];

				if (display[pos] == 0x1 && lsb == 1) {
					V[0xF] = 0x1;
				}

				display[pos] = change;
				data = data >> 1;
			}
		}
	}
};

void render(SDL_Renderer *renderer, SDL_Texture *texture) {
	SDL_FRect dest = {0, 0, 1280, 640};
	SDL_RenderClear(renderer);
	SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
	SDL_RenderTexture(renderer, texture, NULL, &dest);
	SDL_RenderPresent(renderer);
}

int main(int argc, char *argv[]) {

	if (argc < 2) {
		printf("No ROM filename provided\n");
		return 1;
	}

	ifstream file(argv[1], ios::binary);
	if (!file.is_open()) {
		printf("Failed to open ROM: %s\n", argv[1]);
		return 1;
	}

	SDL_Init(SDL_INIT_VIDEO);

	Chip8 chip;
	chip.initChip8(file);

	chrono::steady_clock::time_point last_cpu_tick = chrono::steady_clock::now();

	// declare rendering objects
	SDL_Window *sdl_window = SDL_CreateWindow("test", WIDTH, HEIGHT, 0);
	SDL_Renderer *renderer = SDL_CreateRenderer(sdl_window, nullptr);
	SDL_Texture *texture =
		SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STREAMING, 64, 32);
	SDL_Event event;
	array<uint32_t, 64 * 32> pixels{};

	int is_running = 1;
	while (is_running) {
		while (SDL_PollEvent(&event)) {
			if (event.type == SDL_EVENT_QUIT) {
				is_running = 0;
			}
		}
		chip.update_timers();
		chrono::steady_clock::time_point now = chrono::steady_clock::now();

		if (now - last_cpu_tick >= cpu_interval) {
			chip.execute_next();
			last_cpu_tick += cpu_interval;
		}

		// convert display pixels to RGBA8888 format
		pixels = chip.get_display();
		for (auto &pixel : pixels) {
			pixel == 0x0 ? pixel = 0xFF : pixel = 0xFFFFFFFF;
		}

		SDL_UpdateTexture(texture, NULL, pixels.data(), 64 * sizeof(uint32_t));
		render(renderer, texture);
	}

	SDL_DestroyTexture(texture);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(sdl_window);
	SDL_Quit();
}