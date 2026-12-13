#include "RandomGenerator.h"

std::mt19937& RandomGenerator::Engine() {
	static std::mt19937 engine(std::random_device{}());
	return engine;
}

int RandomGenerator::Int(int minimum, int maximum) {
	return std::uniform_int_distribution<int>(minimum, maximum)(Engine());
}

double RandomGenerator::Probability() {
	return std::uniform_real_distribution<double>(0.0, 1.0)(Engine());
}

void RandomGenerator::Seed(std::mt19937::result_type seed) { Engine().seed(seed); }

std::mt19937 RandomGenerator::GetState() { return Engine(); }

void RandomGenerator::SetState(const std::mt19937& state) { Engine() = state; }
