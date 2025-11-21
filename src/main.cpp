#include <iostream>
#include <torch/torch.h>

int main() {
  std::cout << "LibTorch Starter Project" << std::endl;
  std::cout << "========================" << std::endl;

  // Create a random tensor
  torch::Tensor tensor = torch::rand({3, 4});
  std::cout << "\nRandom 3x4 tensor:\n" << tensor << std::endl;

  // Perform a simple operation
  torch::Tensor result = tensor * 2.0;
  std::cout << "\nTensor multiplied by 2:\n" << result << std::endl;

  // Check if CUDA is available (should be false for CPU-only build)
  std::cout << "\nCUDA available: " << (torch::cuda::is_available() ? "Yes" : "No") << std::endl;

  // Create and use a simple neural network layer
  torch::nn::Linear linear(4, 2);
  torch::Tensor output = linear->forward(tensor);
  std::cout << "\nLinear layer output (3x2):\n" << output << std::endl;

  std::cout << "\nLibTorch is working correctly!" << std::endl;
  return 0;
}