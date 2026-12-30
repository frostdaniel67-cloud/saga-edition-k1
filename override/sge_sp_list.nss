// Who can come from the spawn menu. Written by src/saga_spawn.py.
int SpSees(object oMe, vector vEye, vector vAt)
{
    location lAt = Location(vAt, 0.0);
    float fWide = VectorMagnitude(vEye - vAt) + 1.0;
    object oSeen = GetFirstObjectInShape(SHAPE_SPHERE, fWide, lAt, TRUE, OBJECT_TYPE_CREATURE);
    while (GetIsObjectValid(oSeen))
    {
        if (oSeen == oMe) return TRUE;
        oSeen = GetNextObjectInShape(SHAPE_SPHERE, fWide, lAt, TRUE, OBJECT_TYPE_CREATURE);
    }
    return FALSE;
}

int MOST_LEVEL = 20;
int FIGHTERS = 16;

string NameOf(int n)
{
    if (n == 0) return "Sith Trooper";
    if (n == 1) return "Thug";
    if (n == 2) return "Mercenary";
    if (n == 3) return "Mandalorian";
    if (n == 4) return "Sith Officer";
    if (n == 5) return "Bounty Hunter";
    if (n == 6) return "Dark Jedi";
    if (n == 7) return "Sith Assassin";
    if (n == 8) return "Gladiator";
    if (n == 9) return "War Droid";
    if (n == 10) return "Sith Lord";
    if (n == 11) return "Jedi Master";
    if (n == 12) return "Mandalorian Champion";
    if (n == 13) return "Crime Lord";
    if (n == 14) return "Kath Hound";
    if (n == 15) return "Rancor";
    if (n == 16) return "Sith patrol";
    if (n == 17) return "Sith strike team";
    if (n == 18) return "Mandalorian squad";
    if (n == 19) return "Gang";
    if (n == 20) return "Sith Lord and guards";
    return "";
}

string TagOf(int n)
{
    if (n == 0) return "sgs_sithtroop";
    if (n == 1) return "sgs_thug";
    if (n == 2) return "sgs_merc";
    if (n == 3) return "sgs_mandalorian";
    if (n == 4) return "sgs_sithofficer";
    if (n == 5) return "sgs_bounty";
    if (n == 6) return "sgs_darkjedi";
    if (n == 7) return "sgs_sithassassin";
    if (n == 8) return "sgs_gladiator";
    if (n == 9) return "sgs_wardroid";
    if (n == 10) return "sgs_boss_sithlord";
    if (n == 11) return "sgs_boss_jedimaster";
    if (n == 12) return "sgs_boss_mandalorian";
    if (n == 13) return "sgs_boss_crimelord";
    if (n == 14) return "sgs_kath";
    if (n == 15) return "sgs_rancor";
    return "";
}

// Who has the place i in a squad. The first one leads.
int MemberOf(int n, int i)
{
    if (i == 0)
    {
        if (n == 16) return 4;
        if (n == 17) return 6;
        if (n == 18) return 12;
        if (n == 19) return 13;
        if (n == 20) return 10;
    }
    if (n == 16)
    {
        return 0;
    }
    if (n == 17)
    {
        if ((i - 1) % 4 == 0) return 7;
        if ((i - 1) % 4 == 1) return 0;
        if ((i - 1) % 4 == 2) return 6;
        return 0;
    }
    if (n == 18)
    {
        return 3;
    }
    if (n == 19)
    {
        if ((i - 1) % 4 == 0) return 1;
        if ((i - 1) % 4 == 1) return 2;
        if ((i - 1) % 4 == 2) return 1;
        return 5;
    }
    if (n == 20)
    {
        if ((i - 1) % 2 == 0) return 6;
        return 7;
    }
    return n;
}
