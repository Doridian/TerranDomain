// The special attacks and powers that The Art of Conquest's computer players use in a fight (our file). Who has an order of this
// kind never waits for it: a computer player decides each time that one of his units gets a target.
#ifndef AOC_COMPUTER_ATTACKS_H
#define AOC_COMPUTER_ATTACKS_H

class EEComplexUnit;
class EECPAttackSubGroupUnit;
class EEPlayer;

// Whether a crusader converts this target in place of fighting it: one in three, of those that can be
bool ConvertsTarget(EEComplexUnit *unit, EEComplexUnit *target);
// After a unit got a target: flaming arrows, a capital ship's special shot, or Fanaticism
void UseSpecialAttack(EEComplexUnit *unit, EEComplexUnit *target);
// A cyber ninja's logic bomb or the explosives of a commando, for the best of its group's targets. aoc:00466066
bool SabotagesBuilding(EECPAttackSubGroupUnit *unit);
// A plane with paratroopers drops them where the target is, if that's on land. aoc:00405db0
bool DropsAtTarget(EECPAttackSubGroupUnit *unit, EEComplexUnit *target);
// What all citizens research for a player with Bundeswehr, before they fight: soldiers, or 0
int GetCitizensSoldier(EEComplexUnit *citizen);

#endif
