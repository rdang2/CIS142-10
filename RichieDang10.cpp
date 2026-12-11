// CIS 142 Introduction to C++ Fall 2026
// Program #10: The Noah's Ark Inventory Application
// Author: Richie Dang
// Date Due: 11 December 2026
//
// The objective of this program is to track a set of animals on Noah's Ark
// over 36 months as they age, breed, and die.
// Winning at 36 months means all 6 species are still alive and able to
// reproduce (at least 1 male and 1 female of each species).
// Animals older than 12 months have a 3% chance of dying each month.
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

enum class Gender { Male, Female };

const size_t MAX_ARK_CAPACITY = 50;
const int WIN_MONTH = 36;
const std::string SAVE_FILE = "ark_save.txt";

// Base class for all the animals on the ark.
class Animal {
protected:
  std::string species;
  Gender gender;
  int ageInMonths;

public:
  Animal(const std::string &animalSpecies, Gender animalGender,
         int initialAge = 0)
      : species(animalSpecies), gender(animalGender), ageInMonths(initialAge) {}

  virtual ~Animal() = default;

  std::string getSpecies() const { return species; }
  Gender getGender() const { return gender; }
  int getAge() const { return ageInMonths; }
  void ageOneMonth() { ageInMonths++; }

  // Returns "male" or "female" as a string for printing.
  std::string getGenderText() const {
    return (gender == Gender::Male) ? "male" : "female";
  }

  virtual std::string getType() const = 0;
  virtual bool isFertile() const = 0;
};

// Mammals give birth once every 12 months.
class Mammal : public Animal {
public:
  using Animal::Animal;
  std::string getType() const override { return "Mammal"; }
  bool isFertile() const override {
    return (gender == Gender::Female && ageInMonths > 0 &&
            ageInMonths % 12 == 0);
  }
};

// Fish give birth once every 6 months.
class Fish : public Animal {
public:
  using Animal::Animal;
  std::string getType() const override { return "Fish"; }
  bool isFertile() const override {
    return (gender == Gender::Female && ageInMonths > 0 &&
            ageInMonths % 6 == 0);
  }
};

// Birds give birth once every 9 months.
class Bird : public Animal {
public:
  using Animal::Animal;
  std::string getType() const override { return "Bird"; }
  bool isFertile() const override {
    return (gender == Gender::Female && ageInMonths > 0 &&
            ageInMonths % 9 == 0);
  }
};

// Function prototypes so the compiler knows about them before main.
std::unique_ptr<Animal> createAnimal(const std::string &type,
                                     const std::string &species, Gender gender,
                                     int age);
void initializeArk(std::vector<std::unique_ptr<Animal>> &ark);
void printInventory(const std::vector<std::unique_ptr<Animal>> &ark);
bool checkGameOver(const std::vector<std::unique_ptr<Animal>> &ark,
                   std::string &reason);
void advanceOneMonth(std::vector<std::unique_ptr<Animal>> &ark, int &month,
                     bool &gameOver, std::string &reason);
bool saveGame(const std::string &filename, int month,
              const std::vector<std::unique_ptr<Animal>> &ark);
bool loadGame(const std::string &filename, int &month,
              std::vector<std::unique_ptr<Animal>> &ark);

// Creates a new animal object based on what type it is.
std::unique_ptr<Animal> createAnimal(const std::string &type,
                                     const std::string &species, Gender gender,
                                     int age) {
  if (type == "Mammal") {
    return std::unique_ptr<Animal>(new Mammal(species, gender, age));
  }
  if (type == "Fish") {
    return std::unique_ptr<Animal>(new Fish(species, gender, age));
  }
  if (type == "Bird") {
    return std::unique_ptr<Animal>(new Bird(species, gender, age));
  }
  return nullptr;
}

// Starts the ark off with 1 male and 1 female for each of the 6 species.
void initializeArk(std::vector<std::unique_ptr<Animal>> &ark) {
  ark.clear();
  const std::string types[6] = {"Mammal", "Mammal", "Fish",
                                "Fish",   "Bird",   "Bird"};
  const std::string names[6] = {"cat",   "dog",   "goldfish",
                                "shark", "eagle", "parakeet"};

  // Adds one female and one male starting at 0 months old.
  for (int i = 0; i < 6; i++) {
    ark.push_back(createAnimal(types[i], names[i], Gender::Female, 0));
    ark.push_back(createAnimal(types[i], names[i], Gender::Male, 0));
  }
}

// Loops over every animal in the ark and prints out their info.
void printInventory(const std::vector<std::unique_ptr<Animal>> &ark) {
  for (size_t i = 0; i < ark.size(); i++) {
    std::cout << "Animal #" << (i + 1) << ": I am a " << ark[i]->getGenderText()
              << " " << ark[i]->getSpecies() << ", " << ark[i]->getAge()
              << " months old\n";
  }
}

// Checks if any of the 6 species went extinct or cannot breed anymore.
bool checkGameOver(const std::vector<std::unique_ptr<Animal>> &ark,
                   std::string &reason) {
  const std::string requiredSpecies[6] = {"cat",   "dog",   "goldfish",
                                          "shark", "eagle", "parakeet"};

  for (int s = 0; s < 6; s++) {
    int males = 0;
    int females = 0;

    // Counts how many males and females are left for this species.
    for (size_t i = 0; i < ark.size(); i++) {
      if (ark[i]->getSpecies() == requiredSpecies[s]) {
        if (ark[i]->getGender() == Gender::Male) {
          males++;
        } else {
          females++;
        }
      }
    }

    // Ends the game if none are left or if there is no breeding pair.
    if (males + females == 0) {
      reason = "GAME OVER: " + requiredSpecies[s] + " became extinct.";
      return true;
    }
    if (males == 0 || females == 0) {
      reason = "GAME OVER: " + requiredSpecies[s] + " can no longer reproduce.";
      return true;
    }
  }
  return false;
}

// Moves time forward by 1 month and handles aging, deaths, and births.
void advanceOneMonth(std::vector<std::unique_ptr<Animal>> &ark, int &month,
                     bool &gameOver, std::string &reason) {
  month++;

  // Loops through the animals to age them by 1 month and check if they die.
  for (size_t i = 0; i < ark.size();) {
    ark[i]->ageOneMonth();
    if (ark[i]->getAge() > 12 && std::rand() % 100 < 3) {
      std::cout << "A " << ark[i]->getGenderText() << " "
                << ark[i]->getSpecies() << " died.\n";
      // i is cast into ptrdiff_t to match the iterator type when erasing.
      ark.erase(ark.begin() + static_cast<std::ptrdiff_t>(i));
    } else {
      // Only increases i if the animal lived so we do not skip the next one.
      i++;
    }
  }

  // Checks right away if any species died out or lost a mate.
  if (checkGameOver(ark, reason)) {
    gameOver = true;
    return;
  }

  // Saves current size so newborn babies do not get checked in the same month.
  size_t currentCount = ark.size();
  for (size_t i = 0; i < currentCount; i++) {
    // Fertile females give birth if the ark still has room under 50 animals.
    if (ark[i]->isFertile() && ark.size() < MAX_ARK_CAPACITY) {
      Gender babyGender =
          (std::rand() % 2 == 0) ? Gender::Male : Gender::Female;
      ark.push_back(
          createAnimal(ark[i]->getType(), ark[i]->getSpecies(), babyGender, 0));
    }
  }
}

// Saves the current month and all the animals to a text file.
bool saveGame(const std::string &filename, int month,
              const std::vector<std::unique_ptr<Animal>> &ark) {
  std::ofstream outFile(filename);
  if (!outFile) {
    return false;
  }

  outFile << month << " " << ark.size() << "\n";
  for (size_t i = 0; i < ark.size(); i++) {
    // Converts gender to 0 or 1 so it is easy to read back from the file.
    int genderCode = (ark[i]->getGender() == Gender::Male) ? 0 : 1;
    outFile << ark[i]->getType() << " " << ark[i]->getSpecies() << " "
            << genderCode << " " << ark[i]->getAge() << "\n";
  }
  return outFile.good();
}

// Loads a saved month and animal list from the text file.
bool loadGame(const std::string &filename, int &month,
              std::vector<std::unique_ptr<Animal>> &ark) {
  std::ifstream inFile(filename);
  if (!inFile) {
    return false;
  }

  int loadedMonth = 0;
  size_t count = 0;
  if (!(inFile >> loadedMonth >> count)) {
    return false;
  }

  // Reads each animal's info into a temporary vector first.
  std::vector<std::unique_ptr<Animal>> loadedArk;
  for (size_t i = 0; i < count; i++) {
    std::string type;
    std::string species;
    int genderCode = 0;
    int age = 0;

    if (!(inFile >> type >> species >> genderCode >> age)) {
      return false;
    }

    Gender gender = (genderCode == 0) ? Gender::Male : Gender::Female;
    std::unique_ptr<Animal> animal = createAnimal(type, species, gender, age);
    if (!animal) {
      return false;
    }
    loadedArk.push_back(std::move(animal));
  }

  month = loadedMonth;
  ark = std::move(loadedArk);
  return true;
}

int main() {
  // Seeds the random number generator using the current time.
  std::srand(static_cast<unsigned int>(std::time(nullptr)));

  std::vector<std::unique_ptr<Animal>> ark;
  initializeArk(ark);

  int month = 0;
  bool gameOver = false;
  std::string reason;

  // Main game loop that keeps running until the player quits or loses.
  while (!gameOver) {
    std::cout << "You have been on the ark for " << month
              << " months. Would you like to:\n"
              << "1 - Let another month pass\n"
              << "2 - Check inventory\n"
              << "3 - Quit\n"
              << "4 - Save game\n"
              << "5 - Load game\n";

    int choice = 0;
    // Clears the error flag and bad input if the user enters a non-number.
    if (!(std::cin >> choice)) {
      std::cin.clear();
      std::cin.ignore(1000, '\n');
      continue;
    }

    if (choice == 1) {
      advanceOneMonth(ark, month, gameOver, reason);
      if (gameOver) {
        std::cout << reason << "\n";
      } else if (month == WIN_MONTH) {
        std::cout << "Congratulations! You reached 36 months with all species "
                     "intact!\n";
      }
    } else if (choice == 2) {
      printInventory(ark);
    } else if (choice == 3) {
      return 0;
    } else if (choice == 4) {
      if (saveGame(SAVE_FILE, month, ark)) {
        std::cout << "Game saved.\n";
      } else {
        std::cout << "Error saving game.\n";
      }
    } else if (choice == 5) {
      if (loadGame(SAVE_FILE, month, ark)) {
        std::cout << "Game loaded.\n";
        // Checks if the loaded save file already has an extinct species.
        if (checkGameOver(ark, reason)) {
          std::cout << reason << "\n";
          gameOver = true;
        }
      } else {
        std::cout << "Error loading game.\n";
      }
    }
  }

  return 0;
}
