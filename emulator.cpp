#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <stack>
#include <string>

class Chip8 {
  private:
	uint16_t PC;
	uint16_t I;

	uint8_t delay_timer;
	uint8_t sound_timer;

	std::array<uint8_t, 4096> memory;

	std::array<uint8_t, 16> V;
	std::stack<uint16_t> stack;
	std::array<uint8_t, 64 * 32> display;

	void run_chip(std::string word) {
		uint32_t opcode = stoi(word, nullptr, 16);
		uint8_t n = opcode / 1000 % 10;
		uint8_t x = opcode / 100 % 10;
		uint8_t y = opcode / 10 % 10;
		uint8_t z = opcode % 10;

		uint16_t xy = opcode / 10 % 100;
		uint16_t yz = opcode % 100;
		uint16_t xyz = opcode % 1000;

		switch (n) {
		case 0:
			if (z == 0) {
				for (int i = 0; i < display.size(); i++) {
					display[i] = 0;
				}
			} else
				RET();
		case 1:
			JP(xyz);
		case 2:
			CALL(xyz);
		case 3:
			SE(x, yz);
		case 4:
			SNE(x, yz);
		case 5:
			SE(x, y);
		case 6:
			LD(x, yz);
		case 7:
			ADD(x, yz);
		case 8:
			switch (z) {
			case 0:
				LD(x, y);
			case 1:
				OR(x, y);
			case 2:
				AND(x, y);
			case 3:
				XOR(x, y);
			case 4:
				ADD(x, y);
			case 5:
				SUB(x, y);
			case 6:
				SHR(x);
			case 7:
				SUBN(x, y);
			case 0xE:
				SHL(x);
			}
		case 9:
			SNE(x, y);
		case 0xA:
			LD(xyz);
		case 0xB:
			JP(xyz);
		case 0xC:
			RND(x, yz);
		case 0xD:
			DRW(x, y, z);
		case 0xE:
			switch (z) {
			case 0xE:
				SKP(x);
			case 1:
				SKNP(x);
			}
		case 0xF:
			switch (yz) {
			case 0x07:
				Fx07(x);
			case 0x0A:
				Fx0A(x);
			case 0x15:
				Fx15(x);
			case 0x18:
				Fx18(x);
			case 0x1E:
				Fx1E(x);
			case 0x29:
				Fx29(x);
			case 0x33:
				Fx33(x);
			case 0x55:
				Fx55(x);
			case 0x65:
				Fx65(x);
			}
		}
	}

  public:
	void initChip8() {
		PC = 0x200;
		I = 0;
		CLS();
	}

	// clear the display
	void CLS() {
		for (int i = 0; i < display.size(); i++) {
			display[i] = 0;
		}
	}

	void RET() { PC = stack.pop(); }

	void JP(uint16_t addr) { PC = addr; }

	void CALL(uint16_t addr) {
		stack.push(PC);
		PC = addr;
	}

	void SE(uint8_t x, uint16_t byte) { V[x] == byte ? PC += 2 : NULL; }

	void SNE(uint8_t x, uint16_t byte) { V[x] != byte ? PC += 2 : NULL; }

	void SE(uint8_t x, uint8_t y) { V[x] == V[y] ? PC += 2 : NULL; }

	void LD(uint8_t x, uint16_t byte) { V[x] = byte; }

	void ADD(uint8_t x, uint16_t byte) { V[x] += byte; }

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

	void JP(uint16_t addr) { PC += (V[0] + addr); }

	void RND(uint8_t x, uint8_t byte) {
		srand(time(0));
		int random = rand() % 251;
		V[x] = random & byte;
	}

	void DRW(uint8_t x, uint8_t y, uint8_t nibble) {}

	void SKP(uint8_t x) {}
	void SKNP(uint8_t x) {}

	void Fx07(uint8_t x) { V[x] = delay_timer; }

	void Fx0A(uint8_t, uint8_t K) {
		while (input != K) {
			continue;
		}
		V[x] = input;
	}

	void Fx15(uint8_t x) { delay_timer = V[x]; }

	void Fx18(uint8_t x) { sound_timer = V[x]; }

	void Fx1E(uint8_t x) { I += V[x]; }

	void Fx29(uint8_t x) {}

	void Fx33(uint8_t x) {
		memory[I] = V[x] / 100;
		memory[I + 1] = V[x] / 10 % 10;
		memory[I] = V[x] % 10;
	}

	void Fx55(uint8_t x) {
		V[x] = V[0];
		I += x + 1;
	}

	void Fx65(uint8_t x) {
		V[x] = V[0];
		I += x + 1;
	}
};

int main() {
	std::ifstream file;
	file.open(".txt");
	if (!file.is_open())
		return 1;

	Chip8 *chip = new Chip8();
	chip->initChip8();

	std::string word;
	while (file >> word) {
		Chip8().run(word);
	}
}