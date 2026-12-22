#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <stack>

class Chip8 {
  private:
	uint16_t PC;
	uint16_t I;

	uint8_t delay_timer;
	uint8_t sound_timer;

	std::array<uint8_t, 16> V;
	std::stack<uint16_t> stack;
	std::array<std::array<int, 64>, 32> display;

  public:
	// clear the display
	void CLS() {
		for (int i{}; i < display.size(); i++) {
			for (int j{}; j < display[0].size(); j++) {
				display[i][j] = 0;
			}
		}
	}

	void RET() { PC = stack.pop(); }

	void JP(uint16_t addr) { PC = addr; }

	void CALL(uint16_t addr) {
		stack.push(PC);
		PC = addr;
	}

	void SE(uint8_t x, uint8_t byte) { V[x] == byte ? PC += 2 : NULL; }

	void SNE(uint8_t x, uint8_t byte) { V[x] != byte ? PC += 2 : NULL; }

	void SE(uint8_t x, uint8_t y) { V[x] == V[y] ? PC += 2 : NULL; }

	void LD(uint8_t x, uint8_t byte) { V[x] = byte; }

	void ADD(uint8_t x, uint8_t byte) { V[x] += byte; }

	void LD(uint8_t x, uint8_t y) { V[x] = V[y]; }

	void OR(uint8_t x, uint8_t y) { V[x] = V[x] | V[y]; }

	void AND(uint8_t x, uint8_t y) { V[x] = V[x] & V[y]; }

	void XOR(uint8_t x, uint8_t y) { V[x] = V[x] ^ V[y]; }

	void ADD(uint8_t x, uint8_t y) {
		int temp = V[x] + V[y];
		if (temp > 255) {
			V[0xF] = 1;
			V[x] = temp | 0x00;
		}
	}

	void SUB(uint8_t x, uint8_t y) {
		V[x] == V[y] ? V[0xF] = 0 : NULL;
		V[x] -= V[y];
	}

	void SHR(uint16_t x) {
		int temp = V[x] % 2;
		if (temp != 0) {
			V[0xF] = 1;
		} else {
			V[0xF] = 0;
			V[x] = V[x] / 2;
		}
	}

	void SUBN(uint8_t x, uint8_t y) {
		V[x] == V[y] ? V[0xF] = 0 : NULL;
		V[x] -= V[y];
	}

	void SHL(uint16_t x) {
		int temp = V[x] | 0x80;
		if (temp != 0) {
			V[0xF] = 1;
		} else {
			V[0xF] = 0;
			V[x] = V[x] * 2;
		}
	}

	void SNE(uint8_t x, uint8_t y) { V[x] != V[y] ? PC += 2 : NULL; }

	void LD(uint16_t addr) { I = addr; }

	void JP(uint16_t addr) { PC += V[0] += addr; }

	void RND(uint8_t x, uint8_t byte) {
		srand(time(0));
		int random = rand() % 251;
		V[x] = random & byte;
	}

	void DRW(uint8_t x, uint8_t y, uint8_t nibble) {}

	void SKP(uint8_t x) {}
	void SKNP(uint8_t x) {}

	void LD(uint8_t x) { V[x] = delay_timer; }

	void LD(uint8_t, uint8_t K) {
		while (input != K) {
			continue;
		}
		V[x] = input;
	}

	void LD(uint8_t x) { delay_timer = V[x]; }

	void LD(uint8_t x) { sound_timer = V[x]; }

	void ADD(uint8_t x) { I += V[x]; }

	void LD(uint8_t x) {}

	void LD(uint8_t x) {
		memory[i] = V[x] / 100;
		memory[i + 1] = V[x] / 10 % 10;
		memory[i] = V[x] % 10;
	}

	void LD(uint8_t x) {
		V[x] = V[0];
		I += x + 1;
	}
};