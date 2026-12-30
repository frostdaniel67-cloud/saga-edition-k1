#!/usr/bin/env python3
"""Writes the parts of the spawn menu that repeat: the fighters for each level, the conversation and
its small scripts. Usage: saga_spawn.py k1|tsl <folder of the mod>. The rest is in override/sge_sp_inc.nss."""
import sys, os

game, out = sys.argv[1], sys.argv[2]
K1 = game == 'k1'
MOST = 20 if K1 else 40

# ---- Weapons, a better one from level 8, 15 and 25 on
W = dict(
    rifle=['g_w_blstrrfl001', 'g_w_blstrrfl002', 'g_w_blstrrfl003', 'g_w_blstrrfl004'],
    carbine=['g_w_blstrcrbn001', 'g_w_blstrcrbn002', 'g_w_blstrcrbn003', 'g_w_blstrcrbn004'],
    pistol=['g_w_blstrpstl001', 'g_w_blstrpstl002', 'g_w_blstrpstl003', 'g_w_blstrpstl004'],
    sword=['g_w_vbroswrd01', 'g_w_vbroswrd02', 'g_w_vbroswrd03', 'g_w_vbroswrd04'],
    double=['g_w_vbrdblswd01', 'g_w_vbrdblswd02', 'g_w_vbrdblswd03', 'g_w_vbrdblswd03'],
) if K1 else dict(
    rifle=['w_brifle_04', 'w_brifle_12', 'w_brifle_19', 'w_brifle_30'],
    carbine=['w_brifle_01', 'w_brifle_01', 'w_brifle_24', 'w_brifle_24'],
    pistol=['w_blaste_01', 'w_blaste_09', 'w_blaste_12', 'w_blaste_22'],
    sword=['w_melee_06', 'w_melee_06', 'w_melee_21', 'w_melee_22'],
    double=['w_melee_12', 'w_melee_12', 'w_melee_15', 'w_melee_28'],
)
W['red'] = ['g_w_lghtsbr02'] * 4
W['blue'] = ['g_w_lghtsbr01'] * 4
W['claw'] = ['g_w_crslash002', 'g_w_crslash003', 'g_w_crslash004', 'g_w_crslash005']
W['bigclaw'] = ['g_w_crslash003', 'g_w_crslash004', 'g_w_crslash005', 'g_w_crslash005']
def tier(level): return (level >= 8) + (level >= 15) + (level >= 25)

POWER, CRIT, FLURRY, BLAST, RAPID, SNIPE = (28, 17, 83), (8, 19, 81), (11, 91, 53), (29, 18, 82), (30, 92, 26), (31, 20, 77)
DARK = [(1, 23), (1, 43), (3, 50), (4, 8), (6, 35), (8, 9), (10, 27), (12, 34), (15, 25), (18, 26)]
LIGHT = [(1, 23), (1, 46), (3, 18), (4, 8), (6, 29), (8, 10), (10, 27), (12, 34), (15, 44), (18, 26)]
P = lambda k1, tsl: k1 if K1 else tsl

# name, tag, look, soundset, class, weapon, lines, vitality per level, Str Dex Con Int Wis Cha, alignment, what else
# The tag and the name say to the rules what somebody is: see Who in override/sge_who.nss.
C = [
    ('Sith Trooper', 'sgs_sithtroop', 28, P(66, 18), 0, 'rifle', (BLAST, RAPID), 6, (12, 15, 12, 10, 10, 8), 20, {}),
    ('Thug', 'sgs_thug', P(27, 659), P(47, 11), 2, 'pistol', (BLAST, RAPID), 5, (12, 14, 12, 10, 9, 10), 35, {}),
    ('Mercenary', 'sgs_merc', P(385, 464), P(47, 32), 0, 'sword', (POWER, FLURRY), 7, (15, 12, 13, 10, 10, 8), 35, {}),
    ('Mandalorian', 'sgs_mandalorian', 35, P(55, 13), 0, 'rifle', (RAPID, SNIPE), 7, (13, 15, 14, 10, 10, 8), 35, {}),
    ('Sith Officer', 'sgs_sithofficer', P(332, 332), P(65, 14), 0, 'pistol', (RAPID, BLAST), 8, (12, 16, 12, 14, 12, 14), 20, {}),
    ('Bounty Hunter', 'sgs_bounty', P(258, 258), P(59, 35), 1, 'carbine', (SNIPE, RAPID), 8, (12, 17, 14, 12, 12, 10), 35, {}),
    ('Dark Jedi', 'sgs_darkjedi', 20, P(41, 17), 3, 'red', (FLURRY, CRIT), 9, (15, 15, 13, 10, 13, 14), 10, dict(force=DARK)),
    ('Sith Assassin', 'sgs_sithassassin', P(41, 459), P(61, 34), 2, 'double', (CRIT, FLURRY), 8, (13, 17, 13, 12, 12, 10), 10, {}),
    ('Gladiator', 'sgs_gladiator', P(452, 465), P(89, 32), 0, 'sword', (FLURRY, POWER), 9, (17, 14, 15, 10, 10, 8), 40, {}),
    ('War Droid', 'sgs_wardroid', 66, P(12, 6), 6, 'carbine', (BLAST, RAPID), 8, (16, 14, 10, 10, 10, 6), 50, dict(race=5)),
    ('Sith Lord', 'sgs_boss_sithlord', P(379, 379), P(41, 17), 3, 'red', (POWER, CRIT), 14, (17, 16, 15, 12, 16, 18), 0, dict(force=DARK)),
    ('Jedi Master', 'sgs_boss_jedimaster', 34, P(51, 15), 3, 'blue', (CRIT, FLURRY), 14, (16, 17, 14, 13, 18, 16), 90, dict(force=LIGHT)),
    ('Mandalorian Champion', 'sgs_boss_mandalorian', 352, P(55, 13), 0, 'double', (POWER, FLURRY), 16, (18, 15, 18, 11, 12, 12), 35, {}),
    ('Crime Lord', 'sgs_boss_crimelord', 388, P(47, 11), 2, 'pistol', (RAPID, SNIPE), 13, (12, 18, 14, 16, 13, 18), 20, {}),
    ('Kath Hound', 'sgs_kath', 245, P(18, 7), 0, 'claw', (), 6, (15, 14, 13, 3, 10, 6), 50, dict(beast=1)),
    ('Rancor', 'sgs_rancor', 309, 24, 0, 'bigclaw', (), 15, (24, 9, 20, 3, 8, 4), 50, dict(beast=2)),
]
# The squads: who leads, and who follows, in turns. sge_sp_inc.nss reads them from the script that this writes.
SQUADS = [
    ('Sith patrol', 'an officer with troopers', 4, [0]),
    ('Sith strike team', 'Dark Jedi with an assassin and troopers', 6, [7, 0, 6, 0]),
    ('Mandalorian squad', 'a champion with warriors', 12, [3]),
    ('Gang', 'a crime lord with thugs, a mercenary and a bounty hunter', 13, [1, 2, 1, 5]),
    ('Sith Lord and guards', 'a Sith Lord with Dark Jedi and assassins', 10, [6, 7]),
]
PLACES = len(C) + len(SQUADS)

def quote(s): return '"' + s.replace('\\', '\\\\').replace('"', '\\"').replace('\n', '\\n') + '"'

def fighter(k, level):
    name, tag, look, sound, cls, weapon, lines, vitality, scores, good, more = C[k]
    ref = 'sgs_%02d_%02d' % (k, level)
    # The attribute that somebody fights with goes up by 1 at every fourth level.
    s = list(scores)
    s[1 if weapon in ('rifle', 'carbine', 'pistol') else 0] += level // 4
    hp = 10 + vitality * level
    fp = 20 + 8 * level if 'force' in more else 0
    feats = [] if 'beast' in more else [93, 39, 40, 43, 44]
    for n, line in enumerate(lines):
        rank = (level >= 1 + 2 * n) + (level >= 6 + 2 * n) + (level >= 12 + 2 * n)
        feats += line[:rank]
    item = W[weapon][tier(level)]
    slots = [16] if 'beast' not in more else [65536] if more['beast'] == 1 else [16384, 32768]
    known = ', KnownList0 = [%s]' % ', '.join('{ __struct_id = 3, Spell = %d, SpellMetaMagic = 0, SpellFlags = 1 }' % p for at, p in more['force'] if level >= at) if fp else ''
    f = [
        ('TemplateResRef', quote(ref)), ('Tag', quote(tag)), ('FirstName', '{ text = %s }' % quote(name)), ('Conversation', '""'),
        ('Appearance_Type', look), ('SoundSetFile', sound), ('PortraitId', 0), ('Gender', 0), ('Phenotype', 0), ('BodyVariation', 0), ('TextureVar', 0), ('BodyBag', 0),
        ('Race', more.get('race', 6)), ('SubraceIndex', 2 if 'beast' in more else 0), ('FactionID', 5), ('GoodEvil', good),
        ('Str', s[0]), ('Dex', s[1]), ('Con', s[2]), ('Int', s[3]), ('Wis', s[4]), ('Cha', s[5]),
        ('HitPoints', hp), ('CurrentHitPoints', hp), ('MaxHitPoints', hp), ('ForcePoints', fp), ('CurrentForce', fp),
        ('NaturalAC', 0), ('refbonus', 0), ('willbonus', 0), ('fortbonus', 0), ('Min1HP', 0), ('Plot', 0), ('IsPC', 0), ('Disarmable', 0), ('NoPermDeath', 0),
        ('NotReorienting', 0), ('Interruptable', 1), ('PartyInteract', 0), ('PerceptionRange', 11), ('WalkRate', 7), ('ChallengeRating', '0.0'),
        ('ClassList', '{ add = [{ __struct_id = 2, Class = %d, ClassLevel = %d%s }] }' % (cls, level, known)),
        ('FeatList', '{ add = [%s] }' % ', '.join('{ __struct_id = 1, Feat = %d }' % x for x in feats)),
        ('SkillList', '{ add = [%s] }' % ', '.join(['{ __struct_id = 0, Rank = 0 }'] * 8)),
        ('Equip_ItemList', '{ add = [%s] }' % ', '.join('{ __struct_id = %d, EquippedRes = %s, Dropable = 0 }' % (x, quote(item)) for x in slots)),
    ]
    if not K1: f.append(('MultiplierSet', 0))
    for field, script in (('Heartbeat', 'heartbt01'), ('OnNotice', 'percept01'), ('SpellAt', 'spellat01'), ('Attacked', 'attacked01'), ('Damaged', 'damage01'), ('Disturbed', 'disturb01'),
                          ('EndRound', 'combend01'), ('EndDialogu', 'endconv'), ('Dialogue', 'dialogue01'), ('Spawn', 'spawn01'), ('Death', 'death01'), ('UserDefine', 'userdef01'), ('OnBlocked', 'blocked01')):
        f.append(('Script' + field, quote('k_def_' + script)))
    return '\n[[records]]\nrecord = "%s:override/utc/%s"\n[records.fields]\n' % (game, ref) + ''.join('%s = %s\n' % x for x in f)

# ---- What the menu needs in the tables
def table(name, label, fields): return '\n[[records]]\nrecord = "%s:2da/%s/%s"\n[records.fields]\n' % (game, name, label) + ''.join('%s = %s\n' % x for x in fields)
text = '# The spawn menu. Written by src/saga_spawn.py.\n'
text += '\n# What the menu remembers: who, which level and how many, six bits each.\n'
for what in 'WLN':
    for bit in range(6): text += table('globalcat', 'SGE_SP_%s_%d' % (what, bit), [('name', '"SGE_SP_%s_%d"' % (what, bit)), ('type', '"Boolean"')])

# ---- The conversation
actions = {}
def press(n):
    actions[n] = 1
    return 'Script = "sge_sp_%03d"' % n if K1 else 'Script = "sge_sp_do", ActionParam1 = %d' % n
ENTRIES, REPLIES = [], []
def reply(words, to=None, n=None):
    REPLIES.append((words, to, n))
    return len(REPLIES) - 1
E_MAIN, E_WHO, E_COMMON, E_ELITE, E_BOSS, E_BEAST, E_SQUAD, E_LEVEL, E_MANY = range(9)
PICK, LEVEL, SHIFT, MANY, GO, CLEAR = 0, 100, 200, 220, 240, 241  # as in sge_sp_inc.nss
back = reply('Back.', E_MAIN)
entry = {}
entry[E_MAIN] = ('SPAWN FIGHTERS\n\nWho: <CUSTOM4720>\nLevel: <CUSTOM4721>\nHow many: <CUSTOM4722>', [
    reply('Let them appear, and fight.', None, GO), reply('Choose who.', E_WHO), reply('Choose the level.', E_LEVEL), reply('Choose how many.', E_MANY),
    reply('Send away everybody who came from this menu.', E_MAIN, CLEAR), reply('Leave.')])
def who(a, b): return [reply(C[i][0] + '.', E_MAIN, PICK + i) for i in range(a, b)] + [back]
entry[E_WHO] = ('Who shall appear?', [reply('Common fighters.', E_COMMON), reply('Elites.', E_ELITE), reply('Bosses.', E_BOSS), reply('Beasts.', E_BEAST), reply('A mixed squad.', E_SQUAD), back])
entry[E_COMMON] = ('Common fighters have few talents and feats.', who(0, 4))
entry[E_ELITE] = ('Elites have nearly as many talents and feats as you would have at their level.', who(4, 10))
entry[E_BOSS] = ('Bosses have as many talents, feats and powers as you would have at their level, and much more vitality.', who(10, 14))
entry[E_BEAST] = ('Beasts have no class and no talents.', who(14, 16))
entry[E_SQUAD] = ('A squad has a leader and the others follow. How many counts all of them together.', [reply('%s: %s.' % x[:2], E_MAIN, PICK + len(C) + i) for i, x in enumerate(SQUADS)] + [back])
entry[E_LEVEL] = ('Level <CUSTOM4721>. You can choose from 1 to %d.' % MOST, [reply('This level is right.', E_MAIN), reply('My own level.', E_MAIN, LEVEL)]
    + [reply(w, E_LEVEL, SHIFT + i) for i, w in enumerate(('1 higher.', '1 lower.', '5 higher.', '5 lower.'))] + [reply('Level %d.' % x, E_MAIN, LEVEL + x) for x in ([1, 5, 10, 15, 20] if K1 else [1, 5, 10, 15, 20, 30, 40])])
entry[E_MANY] = ('How many shall appear?', [reply('One.' if x == 1 else '%d.' % x, E_MAIN, MANY + x) for x in (1, 2, 3, 4, 5, 6, 8, 10)] + [back])
text += '\n[[records]]\nrecord = "%s:override/dlg/sge_spawn"\n[records.fields]\nDelayEntry = 0\nDelayReply = 0\nNumWords = 0\nEndConverAbort = ""\nEndConversation = ""\nSkippable = 1\nConversationType = 0\n' % game
text += 'StartingList = { add = [{ __struct_id = 0, Index = 0, Active = "" }] }\nEntryList = { add = [\n'
for e in range(9):
    links = ', '.join('{ __struct_id = %d, Index = %d, Active = "", IsChild = 0 }' % x for x in enumerate(entry[e][1]))
    text += '    { __struct_id = %d, Speaker = "", Listener = "", Text = { text = %s }, RepliesList = [%s] },\n' % (e, quote(entry[e][0]), links)
text += '] }\nReplyList = { add = [\n'
for i, (words, to, n) in enumerate(REPLIES):
    text += '    { __struct_id = %d, Listener = "", Text = { text = %s }%s%s },\n' % (i, quote(words), '' if n is None else ', ' + press(n),
        '' if to is None else ', EntriesList = [{ __struct_id = 0, Index = %d, Active = "", IsChild = 0 }]' % to)
text += '] }\n\n# The fighters: sgs_<who>_<level>. They leave nothing behind and give no experience.\n'
for k in range(len(C)):
    for level in range(1, MOST + 1): text += fighter(k, level)
write = lambda name, s: open(os.path.join(out, name), 'w', newline='\n').write(s)
write('records/spawn.rec.toml', text)

# ---- The scripts
# KOTOR I has no HasLineOfSight, so there the script asks whom somebody at the other place would see.
SEES = {'tsl': """int SpSees(object oMe, vector vEye, vector vAt)
{
    return HasLineOfSight(vEye, vAt, oMe);
}
""", 'k1': """int SpSees(object oMe, vector vEye, vector vAt)
{
    location lAt = Location(vAt, 0.0);
    float fWide = GetDistanceBetween2(vEye, vAt) + 1.0;
    object oSeen = GetFirstObjectInShape(SHAPE_SPHERE, fWide, lAt, TRUE, OBJECT_TYPE_CREATURE);
    while (GetIsObjectValid(oSeen))
    {
        if (oSeen == oMe) return TRUE;
        oSeen = GetNextObjectInShape(SHAPE_SPHERE, fWide, lAt, TRUE, OBJECT_TYPE_CREATURE);
    }
    return FALSE;
}
""".replace('GetDistanceBetween2(vEye, vAt)', 'VectorMagnitude(vEye - vAt)')}
def cases(rows): return ''.join('    if (n == %d) return %s;\n' % x for x in rows)
write('override/sge_sp_list.nss', '// Who can come from the spawn menu. Written by src/saga_spawn.py.\n' + SEES[game] + '\nint MOST_LEVEL = %d;\nint FIGHTERS = %d;\n\nstring NameOf(int n)\n{\n%s    return "";\n}\n\n' % (MOST, len(C), cases([(i, quote(c[0])) for i, c in enumerate(C)] + [(len(C) + i, quote(x[0])) for i, x in enumerate(SQUADS)]))
    + 'string TagOf(int n)\n{\n%s    return "";\n}\n\n' % cases([(i, quote(c[1])) for i, c in enumerate(C)])
    + '// Who has the place i in a squad. The first one leads.\nint MemberOf(int n, int i)\n{\n    if (i == 0)\n    {\n%s    }\n' % ''.join('        if (n == %d) return %d;\n' % (len(C) + i, x[2]) for i, x in enumerate(SQUADS))
    + ''.join('    if (n == %d)\n    {\n%s        return %d;\n    }\n' % (len(C) + i, ''.join('        if ((i - 1) %% %d == %d) return %d;\n' % (len(x[3]), j, m) for j, m in enumerate(x[3][:-1])), x[3][-1]) for i, x in enumerate(SQUADS))
    + '    return n;\n}\n')
if K1:
    for n in actions: write('override/sge_sp_%03d.nss' % n, '#include "sge_sp_inc"\nvoid main() { Press(%d); }\n' % n)
else: write('override/sge_sp_do.nss', '// What a line of the spawn menu does. ScriptParam1 is its number (see sge_sp_inc).\n#include "sge_sp_inc"\nvoid main() { Press(GetScriptParameter(1)); }\n')
print(game, len(text) // 1024, 'KB', len(actions), 'lines with a script')
