#include <array>
#include <cstdint>

class Chip8 {
  private:
	uint16_t PC;
	uint8_t SP;
	uint16_t I;

	uint8_t d_timer;
	uint8_t s_timer;

	std::array<uint8_t, 16> V;
	std::array<uint16_t, 16> stack;
	std::array<std::array<int, 64>, 32> display;

  public:
};