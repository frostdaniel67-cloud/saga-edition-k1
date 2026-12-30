// What the original Force powers have of their own in this game (see sge_fpow).
int FP_TOLD = 86;          // the first of the ten bits where the rules leave the bonus (FORCE_BITS in src/force.h)
int FP_DICE = 10;           // one die for each level, and at most so many
int FP_CURE = 5;            // what Cure and Heal add to the level, Wisdom and Charisma
int FP_HEAL = 10;
int FP_INSANITY = 12;       // seconds
int FP_WHIRLWIND = 9;
int FP_BEAM_SHOCK = 2066;
int FP_BEAM_STUN_DROID = 2065;
int FP_BEAM_STORM = 2061;
int FP_BLACKOUT = 0;        // seconds of Affliction, or 0 for as long as nobody cures it
int FP_PLAGUE = 0;

// This game has no forms, and droid powers do nothing to mines.
int FpFormBonus() { return 0; }
int FpFormNeeds(object oWho) { return 0; }
int FpFormDamage(int nDamage) { return nDamage; }
float FpFormTime(float fTime) { return fTime; }
int FpEvades(object oWho) { return FALSE; }
int FpStands(object oWho) { return FALSE; }
int FpIsMine(object oMine, int nRank) { return FALSE; }
void FpBlow(object oMine) { }
int FpShares(object oWho) { return FALSE; }
