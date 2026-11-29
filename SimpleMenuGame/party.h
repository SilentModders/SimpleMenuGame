#pragma once
#include "enemies.h"

constexpr int MAX_IV = 15;

class Game;

class PartyMember : public Enemy
{
public:
	PartyMember(Game* mygame);
	std::string GetNickname();
	int GetEV(int st = ATTACK_STAT);
	int GetIV(int st = ATTACK_STAT);
	int GetStat(int st = ATTACK_STAT);
	int GetHealth();
	int GetAttack();
	int GetDefense();
	int GetSpAtk();
	int GetSpDef();
	int GetSpeed();
	int GetHP();
	int GetTotalHP();
	int GetLevel();
	int GetExperience();
	int GetPP(int m = 0);

	int XpForLevel(int level, int curve);

	void AwardEV(int gain = 1, int st = ATTACK_STAT);
	bool AwardXP(int xp = 0);

	bool Create(int basetype, int level);
	bool Create(int basetype, int level,
		int healthIV, int attackIV, int defenseIV, int spAttackIV, int spDefenseIV, int speedIV);

	bool PrintSummary(bool brief = false);

	void SetPP(int m = 0, int p = 0);

	void SetHP(int hp = 0);
	void Heal();

	void SetNickname(std::string nick);

private:
	bool created;

	// IVs and EVs
	int iv[NUM_STATS], ev[NUM_STATS];

	// Calculated Stats
	int health; // Health (Not HP)
	int attack; // Attack
	int defense; // Defense
	int spAtk; // Special Attack
	int spDef; // Special Defense
	int speed; // Speed
	int myLevel; // Level
	int hitP, totalHP; // HP
	int curXp; // Experience

	int pp[MOVE_MEM];

	std::string nickname;

	Game* myGame; // The Game

	bool SetBaseType(int idx);

	void CalcStats();
};
