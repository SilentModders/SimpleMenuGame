#include "text.h"
#include <math.h>
#include <iomanip>
#include "party.h"
#include "game.h"
#include "battle.h"

int ipow(int a, int b) { return int(pow(a, b)); }

constexpr int MAX_EV = 65535;

enum XP_CURVES
{
	XP_SLOW,
	XP_MED_SLOW,
	XP_MED_FAST,
	XP_FAST,
	NUM_XP_TYPES
};

PartyMember::PartyMember(Game* mygame)
{
	created = false;
	myGame = mygame;
	nickname = "";
	health =
	attack =
	defense =
	spAtk =
	spDef =
	speed = 10;
	curXp = 0;
	myLevel = hitP = totalHP = 1;
	for (auto s = 0; s < NUM_STATS; s++)
	{
		iv[s] = ev[s] = 0;
	}
	for (auto p = 0; p < MOVE_MEM; p++)
	{
		pp[p] = 0;
	}
}

bool PartyMember::PrintSummary(bool brief)
{
	if (!created)
	{
		return false;
	}

	std::cout << GetNickname();
	if (nickname != GetName())
	{
		std::cout << " (" << GetName() << ")";
	}
	std::cout << std::endl;
	std::cout << "#" << std::setfill('0') << std::setw(3) << GetIdNum() << std::endl;

	std::cout << "Level " << GetLevel() << std::endl;
	// HP is not used in PC, but is used in the PkBox.
	std::cout << "HP: " << hitP << "/" << totalHP << std::endl;
	std::cout << "XP: " << GetExperience() << " (" << XpForLevel(GetLevel() + 1, GetXpCurve())
		<< " for level " << GetLevel() + 1 << ")" << std::endl;

	std::cout << "Type: " << GetTypeName(GetType());
	if(GetType(false) != Types::NORMAL)
	{
		std::cout << ", " << GetTypeName(GetType(false));
	}
	std::cout << std::endl;

	if (brief)
	{
		/* Shorter summaries in the PC. */
		return true;
	}

	std::cout << "Stats:" << std::endl;
	std::cout << "Health: " << GetStat(HEALTH) << std::endl;
	std::cout << "Attack: " << GetStat(ATTACK_STAT) << std::endl;
	std::cout << "Defense: " << GetStat(DEFENSE) << std::endl;
	std::cout << "Sp.Attack: " << GetStat(SATTACK) << std::endl;
	std::cout << "Sp.Defense: " << GetStat(SDEFENSE) << std::endl;
	std::cout << "Speed: " << GetStat(SPEED) << std::endl;

	std::cout << "Moves:" << std::endl;
	for (auto m = 0; m < MOVE_MEM; m++)
	{
		if (MoveName(m) != "")
		{
			std::cout << MoveName(m)
				<< " (" << GetPP(m) << "/"
				<< myGame->GetCombatSys()->MovesByName(MoveName(m))->GetPP()
				<< ")" << std::endl;
		}
	}

	std::cout << std::endl;
	return true;
}

std::string PartyMember::GetNickname()
{
	return ColoredString(nickname, Color::COLOR_WHITE);
}

void PartyMember::SetNickname(std::string nick)
{
	if (nick != "")
	{
		nickname = nick;
	}
}

int PartyMember::GetEV(int st)
{
	int ret = ev[ATTACK_STAT];
	if ((st >= 0) && (st < NUM_STATS))
	{
		ret = ev[st];
	}
	return ret;
}

int PartyMember::GetIV(int st)
{
	int ret = iv[ATTACK_STAT];
	if ((st >= 0) && (st < NUM_STATS))
	{
		ret = iv[st];
	}
	return ret;
}

int PartyMember::GetStat(int st)
{
	int ret = attack;
	switch (st)
	{
	case HEALTH:
		ret = health;
		break;
	/* case ATTACK is the default value. */
	case DEFENSE:
		ret = defense;
		break;
	case SATTACK:
		ret = spAtk;
		break;
	case SDEFENSE:
		ret = spDef;
		break;
	case SPEED:
		ret = speed;
	}
	return ret;
}
int PartyMember::GetHealth()
{
	return health;
}
int PartyMember::GetAttack()
{
	return attack;
}
int PartyMember::GetDefense()
{
	return defense;
}
int PartyMember::GetSpAtk()
{
	return spAtk;
}
int PartyMember::GetSpDef()
{
	return spDef;
}
int PartyMember::GetSpeed()
{
	return speed;
}
int PartyMember::GetHP()
{
	return hitP;
}

int PartyMember::GetTotalHP()
{
	return totalHP;
}

int PartyMember::GetLevel()
{
	return myLevel;
}

int PartyMember::GetExperience()
{
	return curXp;
}

int PartyMember::GetPP(int m)
{
	if ((m >= 0) && (m < MOVE_MEM))
	{
		if (MoveName(m) != "")
		{
			return pp[m];
		}
	}
	return 0;
}

void PartyMember::SetPP(int m, int p)
{
	std::clamp(m, 0, MOVE_MEM);
	std::clamp(p, 0, myGame->GetCombatSys()->MovesByName(MoveName(m))->GetPP());
	pp[m] = p;
}

int PartyMember::XpForLevel(int level, int curve)
{
	if (level <= 1)
		return 0;

	switch (curve)
	{
	case XP_FAST:
		return 4 * ipow(level, 3) / 5;
	case XP_MED_FAST:
		return ipow(level, 3);
	default:
	case XP_MED_SLOW:
		return int(6.0f / 5 * ipow(level, 3) - 15 * ipow(level, 2) + 100 * level - 140);
	case XP_SLOW:
		return 5 * ipow(level, 3) / 4;
	}
}

void PartyMember::AwardEV(int gain, int st)
{
	if (gain <= 0)
		return;
	
	if (st < NUM_STATS)
		ev[st] = std::clamp(ev[st] + gain, 0, MAX_EV);
	CalcStats();
}

bool PartyMember::AwardXP(int xp)
{
	bool leveledUp = false;

	if (xp <= 0)
		return false;

	if (myLevel >= MAX_LEVEL)
	{
		/* EVs can be earned
		 * for a long time.
		//*/
		CalcStats();
		return false;
	}

	curXp += xp;

	while (XpForLevel(myLevel + 1, GetXpCurve()) <= curXp)
	{
		leveledUp = true;
		myLevel++;
		std::cout << nickname << " reached level " << myLevel << "!" << std::endl;
		if (myLevel >= GetEvoLevel())
		{
			std::cout << nickname << " is evolving!" << std::endl;
			std::string oldName = nickname;
			bool nicknamed = (nickname != GetName());
			SetIdNum(GetIdNum() + 1);
			SetBaseType(GetIdNum());
			std::cout << oldName << " evolved into " << GetName() << "!" << std::endl;
			if (!nicknamed)
				nickname = GetName();
		}
		// FIXME: Check for new moves based on level/evolution.
	}

	/* HP is calculated each time
	 * because EVs can raise the HP.
	//*/
	float hpFrac = float(hitP / totalHP);
	CalcStats();
	SetHP(int(hpFrac * totalHP));

	return true;
}

bool PartyMember::Create(int basetype, int level)
{
	for (auto s = 0; s < NUM_STATS; s++)
	{
		iv[s] = random_int(1, MAX_IV);
	}
	Create(basetype, level, iv[HEALTH], iv[ATTACK_STAT], iv[DEFENSE], iv[SATTACK], iv[SDEFENSE], iv[SPEED]);
	return true;
}
bool PartyMember::Create(int basetype, int level, int healthIV, int attackIV, int defenseIV, int spAttackIV, int spDefenseIV, int speedIV)
{
	if (!SetBaseType(basetype))
		return false;

	nickname = GetName();

	myLevel = std::clamp(level, 1, MAX_LEVEL);
	curXp = XpForLevel(myLevel, GetXpCurve());

	iv[HEALTH] = healthIV;
	iv[ATTACK_STAT] = attackIV;
	iv[DEFENSE] = defenseIV;
	iv[SATTACK] = spAttackIV;
	iv[SDEFENSE]= spDefenseIV;
	iv[SPEED] = speedIV;

	CalcStats();
	hitP = totalHP;

	BuildMoveList(level);

	return true;
}

bool PartyMember::SetBaseType(int idx)
{
	Enemy* basetype = myGame->GetCombatSys()->EnemyFromIndex(idx);

	if (!basetype)
		return false;

	/* BUGBUG: If all stats
	 * reload when evolving,
	 * what if a stat was
	 * raised by a powerup?
	//*/
	Setup(
		basetype->GetName(),
		idx,
		basetype->GetBaseHealth(),
		basetype->GetBaseAttack(),
		basetype->GetBaseDefense(),
		basetype->GetBaseSpAtk(),
		basetype->GetBaseSpDef(),
		basetype->GetBaseSpeed(),
		basetype->GetXpCurve(),
		basetype->GetXpYield(),
		basetype->GetCatchRate(),
		basetype->GetEvoLevel(),
		basetype->GetType(),
		basetype->GetType(false));

	// Get Move List
	if (!created)
	{
		std::map<std::string, int> mMap = basetype->GetAllMoves();
		auto idx = 0;
		for (auto&& item : mMap)
		{
			if (AddMove(item.first, item.second))
			{
				/*
					The loop lists all moves.
					idx mod 4 will get the right
					move for this partymember
					so the PP can be set.
				// */
				idx %= 4;
				pp[idx] = myGame->GetCombatSys()->MovesByName(item.first)->GetPP();
				idx++;
			}
		}
		created = true;
	}

	return true;
}

void PartyMember::CalcStats()
{
	// Base Stats
	int base[NUM_STATS] = { 0 };
	base[HEALTH]  = GetBaseHealth();
	base[ATTACK_STAT] = GetBaseAttack();
	base[DEFENSE] = GetBaseDefense();
	base[SATTACK] = GetBaseSpAtk();
	base[SDEFENSE]= GetBaseSpDef();
	base[SPEED]   = GetBaseSpeed();

	int stat[NUM_STATS] = { 0 };

	// Calc Stats
	for (auto s = 0; s < NUM_STATS; s++)
	{
		stat[s] = ((2 * base[s] + iv[s] + ev[s] / 4) * myLevel) / 100 + 5;
	}

	health = stat[HEALTH];
	attack = stat[ATTACK_STAT];
	defense= stat[DEFENSE];
	spAtk  = stat[SATTACK];
	spDef  = stat[SDEFENSE];
	speed  = stat[SPEED];

	// HP is a stat with a different formula.
	totalHP = ((2 * base[HEALTH] + iv[HEALTH] + ev[HEALTH] / 4 + 100) * myLevel) / 100 + 10;
}

void PartyMember::SetHP(int hp)
{
	hitP = std::clamp(hp, 0, totalHP);
}

void PartyMember::Heal()
{
	for (auto p = 0; p < MOVE_MEM; p++)
	{
		pp[p] = myGame->GetCombatSys()->MovesByName(MoveName(p))->GetPP();
	}
	hitP = totalHP;
	ClearDebuffs();
}
