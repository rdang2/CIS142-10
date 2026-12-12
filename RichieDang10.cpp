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
//
// Extra Credit Features:
// 1. Food and Fish: Animals consume 1 food unit per month. Starving status
// doubles the death rate to 6%. Players can fish for extra food.
// 2. Ark Hull Health: Storms can damage the ark's hull. Players can spend a
// turn repairing it before it hits 0%.
// 3. Random Weather Events: Calm seas, storms, and bountiful catches affect
// hull health and food supplies.
// 4. Status Report: Displays male/female counts per species, food levels, and
// hull health at a glance.
// 5. Fast-Forward: Allows advancing multiple months at once with automatic
// stops on win, game over, or emergency warnings.
// 6. Expanded Save/Load State: Saves and restores food supplies, hull health,
// and total births/deaths alongside the animal inventory.
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

enum class Gender { Male, Female };

const size_t MAX_ARK_CAPACITY = 50;
const int WIN_MONTH = 36;
const int STARTING_FOOD = 150;
const int MAX_HULL_HEALTH = 100;
const std::string SAVE_FILE = "ark_save.txt";

// Tracks the overall condition and extra credit resources of the ark.
struct ArkStatus {
  int month = 0;
  int foodUnits = STARTING_FOOD;
  int hullHealth = MAX_HULL_HEALTH;
  int totalBirths = 0;
  int totalDeaths = 0;
  bool fishedThisMonth = false;
  bool repairedThisMonth = false;
};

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
void initializeArk(std::vector<std::unique_ptr<Animal>> &ark,
                   ArkStatus &status);
void printInventory(const std::vector<std::unique_ptr<Animal>> &ark);
void printStatusReport(const std::vector<std::unique_ptr<Animal>> &ark,
                       const ArkStatus &status);
bool checkGameOver(const std::vector<std::unique_ptr<Animal>> &ark,
                   const ArkStatus &status, std::string &reason);
void triggerWeatherEvent(ArkStatus &status);
void advanceOneMonth(std::vector<std::unique_ptr<Animal>> &ark,
                     ArkStatus &status, bool &gameOver, std::string &reason);
void fishForFood(ArkStatus &status);
void repairHull(ArkStatus &status);
bool saveGame(const std::string &filename, const ArkStatus &status,
              const std::vector<std::unique_ptr<Animal>> &ark);
bool loadGame(const std::string &filename, ArkStatus &status,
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
void initializeArk(std::vector<std::unique_ptr<Animal>> &ark,
                   ArkStatus &status) {
  ark.clear();
  status = ArkStatus{};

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

// Prints a status report of species counts and current ark resources.
void printStatusReport(const std::vector<std::unique_ptr<Animal>> &ark,
                       const ArkStatus &status) {
  const std::string requiredSpecies[6] = {"cat",   "dog",   "goldfish",
                                          "shark", "eagle", "parakeet"};

  std::cout << "\n--- STATUS REPORT (Month " << status.month << " / "
            << WIN_MONTH << ") ---\n";
  std::cout << "Population:    " << ark.size() << " / " << MAX_ARK_CAPACITY
            << "\n";
  std::cout << "Food Supplies: " << status.foodUnits << " units"
            << (status.foodUnits == 0 ? " [STARVING]" : "") << "\n";
  std::cout << "Hull Health:   " << status.hullHealth << "%\n";
  std::cout << "Total Births:  " << status.totalBirths
            << " | Total Deaths: " << status.totalDeaths << "\n\n";

  std::cout << std::left << std::setw(12) << "Species" << std::setw(8)
            << "Males" << std::setw(10) << "Females"
            << "Status\n";
  std::cout << "----------------------------------------\n";

  // Counts males and females per species to show breeding readiness.
  for (int s = 0; s < 6; s++) {
    int males = 0;
    int females = 0;
    for (size_t i = 0; i < ark.size(); i++) {
      if (ark[i]->getSpecies() == requiredSpecies[s]) {
        if (ark[i]->getGender() == Gender::Male) {
          males++;
        } else {
          females++;
        }
      }
    }

    std::string breedingState =
        (males > 0 && females > 0) ? "Can Reproduce" : "AT RISK";
    std::cout << std::left << std::setw(12) << requiredSpecies[s]
              << std::setw(8) << males << std::setw(10) << females
              << breedingState << "\n";
  }
  std::cout << "\n";
}

// Checks if the ark sank or if any species went extinct or cannot breed.
bool checkGameOver(const std::vector<std::unique_ptr<Animal>> &ark,
                   const ArkStatus &status, std::string &reason) {
  if (status.hullHealth <= 0) {
    reason = "GAME OVER: The ark's hull gave out and sank in the storm.";
    return true;
  }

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

// Rolls a random monthly weather event that affects hull health or food.
void triggerWeatherEvent(ArkStatus &status) {
  int roll = std::rand() % 100;

  if (roll < 20) {
    int damage = 8 + (std::rand() % 8);
    status.hullHealth -= damage;
    if (status.hullHealth < 0) {
      status.hullHealth = 0;
    }
    std::cout << "[Weather] A violent storm battered the ark (-" << damage
              << "% hull health).\n";
  } else if (roll < 35) {
    int bonusFood = 10 + (std::rand() % 11);
    status.foodUnits += bonusFood;
    std::cout << "[Weather] Bountiful catch! Schools of fish swam alongside "
                 "the ark (+"
              << bonusFood << " food units).\n";
  } else if (roll < 50) {
    std::cout << "[Weather] Calm seas kept the ark steady this month.\n";
  }
}

// Lets the player fish for extra food once per month.
void fishForFood(ArkStatus &status) {
  if (status.fishedThisMonth) {
    std::cout << "You already fished this month. Advance a month first.\n";
    return;
  }

  int caught = 15 + (std::rand() % 16);
  status.foodUnits += caught;
  status.fishedThisMonth = true;
  std::cout << "You cast nets off the side and caught " << caught
            << " food units (Total: " << status.foodUnits << ").\n";
}

// Lets the player patch up the ark's hull once per month.
void repairHull(ArkStatus &status) {
  if (status.repairedThisMonth) {
    std::cout << "You already repaired the hull this month.\n";
    return;
  }
  if (status.hullHealth >= MAX_HULL_HEALTH) {
    std::cout << "The ark's hull is already at 100% health.\n";
    return;
  }

  int repaired = 10 + (std::rand() % 11);
  status.hullHealth += repaired;
  if (status.hullHealth > MAX_HULL_HEALTH) {
    status.hullHealth = MAX_HULL_HEALTH;
  }
  status.repairedThisMonth = true;
  std::cout << "You patched the timber and restored hull health to "
            << status.hullHealth << "%.\n";
}

// Moves time forward by 1 month and handles weather, food, aging, deaths, and
// births.
void advanceOneMonth(std::vector<std::unique_ptr<Animal>> &ark,
                     ArkStatus &status, bool &gameOver, std::string &reason) {
  status.month++;
  status.fishedThisMonth = false;
  status.repairedThisMonth = false;

  triggerWeatherEvent(status);
  if (checkGameOver(ark, status, reason)) {
    gameOver = true;
    return;
  }

  // Consumes 1 food unit per animal; starving doubles the death rate to 6%.
  int foodNeeded = static_cast<int>(ark.size());
  int deathChance = 3;
  if (status.foodUnits >= foodNeeded) {
    status.foodUnits -= foodNeeded;
  } else {
    status.foodUnits = 0;
    deathChance = 6;
    std::cout << "[Warning] Food supplies ran out! Starving status raised "
                 "the death rate to 6%.\n";
  }

  // Loops through the animals to age them by 1 month and check if they die.
  for (size_t i = 0; i < ark.size();) {
    ark[i]->ageOneMonth();
    if (ark[i]->getAge() > 12 && std::rand() % 100 < deathChance) {
      std::cout << "A " << ark[i]->getGenderText() << " "
                << ark[i]->getSpecies() << " died.\n";
      // i is cast into ptrdiff_t to match the iterator type when erasing.
      ark.erase(ark.begin() + static_cast<std::ptrdiff_t>(i));
      status.totalDeaths++;
    } else {
      // Only increases i if the animal lived so we do not skip the next one.
      i++;
    }
  }

  // Checks right away if any species died out or lost a mate.
  if (checkGameOver(ark, status, reason)) {
    gameOver = true;
    return;
  }

  // Saves current size so newborn babies do not get checked in the same month.
  size_t currentCount = ark.size();
  int birthsThisMonth = 0;
  for (size_t i = 0; i < currentCount; i++) {
    // Fertile females give birth if the ark still has room under 50 animals.
    if (ark[i]->isFertile() && ark.size() < MAX_ARK_CAPACITY) {
      Gender babyGender =
          (std::rand() % 2 == 0) ? Gender::Male : Gender::Female;
      ark.push_back(
          createAnimal(ark[i]->getType(), ark[i]->getSpecies(), babyGender, 0));
      status.totalBirths++;
      birthsThisMonth++;
    }
  }

  if (birthsThisMonth > 0) {
    std::cout << birthsThisMonth
              << " new baby animal(s) were born this month!\n";
  }
}

// Saves the current ark stats and all the animals to a text file.
bool saveGame(const std::string &filename, const ArkStatus &status,
              const std::vector<std::unique_ptr<Animal>> &ark) {
  std::ofstream outFile(filename);
  if (!outFile) {
    return false;
  }

  outFile << status.month << " " << status.foodUnits << " " << status.hullHealth
          << " " << status.totalBirths << " " << status.totalDeaths << " "
          << ark.size() << "\n";

  for (size_t i = 0; i < ark.size(); i++) {
    // Converts gender to 0 or 1 so it is easy to read back from the file.
    int genderCode = (ark[i]->getGender() == Gender::Male) ? 0 : 1;
    outFile << ark[i]->getType() << " " << ark[i]->getSpecies() << " "
            << genderCode << " " << ark[i]->getAge() << "\n";
  }
  return outFile.good();
}

// Loads a saved ark state and animal list from the text file.
bool loadGame(const std::string &filename, ArkStatus &status,
              std::vector<std::unique_ptr<Animal>> &ark) {
  std::ifstream inFile(filename);
  if (!inFile) {
    return false;
  }

  ArkStatus loadedStatus;
  size_t count = 0;
  if (!(inFile >> loadedStatus.month >> loadedStatus.foodUnits >>
        loadedStatus.hullHealth >> loadedStatus.totalBirths >>
        loadedStatus.totalDeaths >> count)) {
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

  status = loadedStatus;
  ark = std::move(loadedArk);
  return true;
}

int main() {
  // Seeds the random number generator using the current time.
  std::srand(static_cast<unsigned int>(std::time(nullptr)));

  std::vector<std::unique_ptr<Animal>> ark;
  ArkStatus status;
  initializeArk(ark, status);

  bool gameOver = false;
  std::string reason;

  // Main game loop that keeps running until the player quits or loses.
  while (!gameOver) {
    std::cout << "\nYou have been on the ark for " << status.month
              << " months. [Pop: " << ark.size() << "/" << MAX_ARK_CAPACITY
              << " | Food: " << status.foodUnits
              << " | Hull: " << status.hullHealth << "%]\n"
              << "Would you like to:\n"
              << "1 - Let another month pass\n"
              << "2 - Check inventory\n"
              << "3 - Quit\n"
              << "4 - Save game\n"
              << "5 - Load game\n"
              << "6 - Fish for extra food\n"
              << "7 - Repair the ark's hull\n"
              << "8 - View status report\n"
              << "9 - Fast-forward multiple months\n";

    int choice = 0;
    // Clears the error flag and bad input if the user enters a non-number.
    if (!(std::cin >> choice)) {
      std::cin.clear();
      std::cin.ignore(1000, '\n');
      std::cout << "Invalid input. Please enter a menu number (1-9).\n";
      continue;
    }

    if (choice == 1) {
      advanceOneMonth(ark, status, gameOver, reason);
      if (gameOver) {
        std::cout << reason << "\n";
      } else if (status.month == WIN_MONTH) {
        std::cout << "Congratulations! You reached 36 months with all species "
                     "intact!\n";
      }
    } else if (choice == 2) {
      printInventory(ark);
    } else if (choice == 3) {
      return 0;
    } else if (choice == 4) {
      if (saveGame(SAVE_FILE, status, ark)) {
        std::cout << "Game saved.\n";
      } else {
        std::cout << "Error saving game.\n";
      }
    } else if (choice == 5) {
      if (loadGame(SAVE_FILE, status, ark)) {
        std::cout << "Game loaded.\n";
        // Checks if the loaded save file already has a losing condition.
        if (checkGameOver(ark, status, reason)) {
          std::cout << reason << "\n";
          gameOver = true;
        }
      } else {
        std::cout << "Error loading game.\n";
      }
    } else if (choice == 6) {
      fishForFood(status);
    } else if (choice == 7) {
      repairHull(status);
    } else if (choice == 8) {
      printStatusReport(ark, status);
    } else if (choice == 9) {
      int monthsToAdvance = 0;
      std::cout << "How many months would you like to fast-forward (1-36)? ";
      if (!(std::cin >> monthsToAdvance) || monthsToAdvance < 1 ||
          monthsToAdvance > 36) {
        std::cin.clear();
        std::cin.ignore(1000, '\n');
        std::cout << "Please enter a valid number between 1 and 36.\n";
        continue;
      }

      // Steps one month at a time so wins, losses, and alerts trigger properly.
      for (int m = 0; m < monthsToAdvance && !gameOver; m++) {
        advanceOneMonth(ark, status, gameOver, reason);
        if (gameOver) {
          std::cout << reason << "\n";
        } else if (status.month == WIN_MONTH) {
          std::cout << "Congratulations! You reached 36 months with all "
                       "species intact!\n";
          break;
        } else if (status.foodUnits == 0 || status.hullHealth <= 25) {
          std::cout << "[Alert] Stopped fast-forward at month " << status.month
                    << " due to starving status or low hull health.\n";
          break;
        }
      }
    } else {
      std::cout << "Please choose an option between 1 and 9.\n";
    }
  }

  return 0;
}
