#ifndef GAME_RANDOM_GENERATOR_H_
#define GAME_RANDOM_GENERATOR_H_

#include <algorithm>
#include <random>

class RandomGenerator {
 public:
	static int Int(int minimum, int maximum);
	static double Probability();
	static void Seed(std::mt19937::result_type seed);
	static std::mt19937 GetState();
	static void SetState(const std::mt19937& state);

	template <typename Iterator>
	static void Shuffle(Iterator first, Iterator last) {
		std::shuffle(first, last, Engine());
	}

 private:
	static std::mt19937& Engine();
};

#endif  // GAME_RANDOM_GENERATOR_H_
