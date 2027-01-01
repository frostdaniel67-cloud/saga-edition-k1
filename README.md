# Saga Edition Rules for KOTOR I

This mod brings rules of the tabletop game Star Wars Saga Edition to the first KOTOR: its fights, its classes, and its feats and talents. It works in Classic combat and in Jedi Academy combat.

## What changes

- **Condition track.** A single hit or power that deals more damage than your damage threshold makes you worse at everything: first by 1, then by 2, 5 and 10. After that you are helpless and stand there stunned for a moment. The same happens to your enemies. There is no pause between two steps. Damage of several hits does not add up, unless you turn off the setting **Only a single hit counts**.
- **Damage threshold.** It is 10, plus your level, your Constitution modifier and the bonus of your class. Large creatures have 5 more, and larger ones 10.
- **Recovery.** You get one step better every 6 seconds.
- **Defense.** It counts three quarters of your level or your armor, whichever is higher. You can change how much of the level counts, see Settings. Talents such as Armored Defense count only the armor that you wear.
- **Saving throws.** They grow with your level, plus the bonus of your class. Force powers are a little harder to resist, to match.
- **Damage.** Every weapon hit deals half the level of the attacker as extra damage.
- **Second wind.** At half of your vitality or less, use the ability Second Wind to get back a quarter of it, or your Constitution score if that is more. Everybody in your party has it. It is with the other abilities (see below), it costs nothing, and it is ready again after 10 minutes. Companions do it on their own.

Your condition is shown in orange above the action bar, and the condition of your target in green at the top.

## Classes

- **Every level can be in any class.** Press Level Up on your character page. First you choose the class of this level. Then come attributes and skills, and after that a page with the talent trees of that class, its bonus feats and all other feats.
- **39 classes:** soldier, scout, scoundrel, noble, technician, the three Jedi, and 31 prestige classes such as Bounty Hunter, Jedi Knight, Sith Apprentice and Sith Lord. [CLASSES.md](CLASSES.md) lists them. On the screen, green classes are open to you, white ones you have, and dark ones need something that you do not have yet. Click on one to read what it gives and what it needs.
- **Class features.** Every prestige class has at least one, such as Familiar Foe of the Bounty Hunter. Most come at the second level of the class and grow with it. 12 of them are abilities, and the others work on their own.
- **Go on as before.** The button at the bottom left takes the level in the class that you have now. The Escape key closes the screen without a level.
- **The noble** is new: a leader who makes the whole party better.
- **A new game starts as usual**, as a soldier, scout or scoundrel. From level 2 on every class is open to you. KOTOR I has no technician, so this mod brings one.
- **Jedi:** the story makes you one, or you take the feat Force Sensitive and then a Jedi class.
- **Feats and talents come at different levels**, as in the book. A class gives a talent at its first level and at every second level after that, and a bonus feat of the class at the levels between. You also get any feat you like at the first level and at every third.
- **Jedi have ten-sided dice** for their vitality. Scouts, scoundrels, nobles and technicians get better at attacking a little more slowly than soldiers and Jedi.
- **A Jedi class** needs the feat Force Sensitive, which anybody but a droid can learn.
- Companions can do all of this as well. Click on the small portrait on your character page to see the page of a companion, and press Level Up there.

### Starting over

Press the semicolon key (;) outside of a fight. The menu has the line "I want to start over from level 1 and choose all my levels again." It is for a character who took levels before you had this mod, or who went wrong.

1. Save your game.
2. Pick that line, and then the class for your first level. The menu shows a line to type, such as `level scout 1`.
3. Leave the menu, open the console, type the line and press Enter. Close the console.
4. The menu comes back by itself. Choose your attributes with the usual 30 points.
5. Take your levels again. You keep your experience, so you can do that right away.

You keep your things, your alignment, and the feats, forms and powers that the story gave you. Feats, talents, Force powers and skills start from nothing. The game picks the skills of the first level for you. Attribute points or Force points that the story once gave you are gone.

For a companion, take control of him first. The console only changes the character that you control.

The console is needed because kjk does not let a mod take levels away. It is off until you give it a key in Options, under Key Mapping. kjk marks a game in which you used it with "Cheats used".

## Feats, talents and Force powers

There are 228 talents in 50 trees, 147 new feats and 39 new Force powers, next to those of the game: [TALENTS.md](TALENTS.md), [FEATS.md](FEATS.md), [POWERS.md](POWERS.md).

You choose all of them on your character page, with the buttons TALENTS, FEATS and POWERS. A plus on a button means that you have something to choose, and the screen says so too. Pick a tab at the top, then a group, then a name to read about it, and click on LEARN THIS. For the talents, each of your classes has a tab. After a new level the page opens by itself. The level-up screen only asks for attributes and skills now. The buttons with the names of your party at the bottom of the menu choose whose talents, feats and powers you see, so you can do this for a companion as well.

**Talents.** A class gives a point at its first level and at every second level after that, and such a point only buys talents from the trees of that class. A Crime Lord gets one at every level. If a tree belongs to several of your classes, each of them can pay. Anybody who is Force Sensitive can take the trees of the Force with the points of any class.

**Feats.** There are two kinds of points:

- ANY FEAT: one at the first level of the character and one at every third level. It buys any feat.
- A bonus feat of a class: one at every second level of that class. It only buys feats from the list of that class. Prestige classes give none. The menu says for each feat which classes have it on their list. A bonus feat pays first if it can.

**Force powers.** You get them with the feat Force Training. Each time you take it, you learn one power and one more for each point of your Wisdom modifier. You can take it six times. If your Wisdom goes up later, you get the additional powers for the feats that you already have. Anybody but a droid can do this: a soldier takes Force Sensitive first, which also gives him Force points, and then Force Training. A Jedi does not need Force Sensitive. Force Training is not on the bonus list of the Jedi, as in the book, so it takes a point for any feat. The lightsaber and Force forms still come from the game.

### Abilities

77 of the talents and 49 of the feats are abilities: what takes an action in the book is something that you use yourself here. The others work on their own.

- An ability is used like a Force power, but most of them cost no Force points, and you do not have to be a Jedi.
- In Classic combat, they are all in the boxes at the bottom left, with the Force powers for yourself. The arrows go through them.
- In Jedi Academy combat, they are on the action bar. The button Action bar on your abilities page changes what is on the bar.
- You do not have to aim exactly. An ability goes for the enemy under your crosshair. If there is none, it takes the one you are fighting, and then the nearest one, best in front of you. If nobody is near enough, it says so and costs nothing.
- The abilities page also has them, under Powers.
- The screen says what you used, how long you still have to wait, or that it had no effect. Some abilities have to beat the Will of an enemy with your Charisma.
- Companions use their abilities on their own in a fight, the attacks too. The name of the ability shows over their heads. They keep a third of their Force points for their other powers. There is a setting to turn this off.

### Use the Force

Use the Force is a skill. The feat Force Sensitive gives it, and so do the classes of the Force, such as Jedi. The skill menu of a new level shows it as a ninth skill, and STATS on the character page has a line for it. The game itself only has room for eight skills with ranks, so this one costs no skill points and has no ranks. As in the book, it is half your level, your Charisma modifier or your Wisdom modifier if that is higher, and 5 because you are trained. Force Focus adds 2, 3 or 5 by its rank, and the condition track lowers it.

All Force powers against enemies, and most of those for yourself and your party, roll a d20 and add that skill. That goes for the powers of this mod and for those of the game.

- Somebody of your party who has Force powers but is not Force Sensitive, for example through another mod, can still use them, but without the 5 for training. Everybody else who has Force powers has the skill, too.
- A power against an enemy has to beat its Reflex, Fortitude or Will Defense. Those are 10 plus the saving throw, and Reflex Defense is the Defense on the character page. A power that hits an area rolls once, and each enemy compares its own defense.
- Many powers also need a result of 10 to 25, and do more for each 5 points above that. If you miss that number, the Force points are gone and nothing happens.
- [POWERS.md](POWERS.md) has the numbers of each power, from the [Force Powers page of the Saga Edition wiki](https://swse.fandom.com/wiki/Force_Powers).
- **The powers of the game itself**, such as Force Push and Shock, compare the result with a defense, too. If it reaches the defense, the power does what it says. With 5 more it does a quarter more, and with 10 more half more: more damage, or more time for a power that deals none. Below the defense most deal half their damage, Stun and Stasis only slow the target, and the others do nothing.
- **Powers of the game for yourself and your party**, such as Heal, Force Valor and Energy Resistance, compare the result with 15. Below 15 they do half, from 20 on a quarter more, and from 25 on half more.
- Force Resistance adds 5 and Force Immunity adds 10 to all three defenses against such a check.
- **What does not roll**: Force Body, Mind Trick, the Speed powers, Force Aura, Force Shield and Force Armor, Force Resistance and Force Immunity, because the game only switches them on and there is nothing that a better result could change. Force Deflection and Force Redirection answer a shot, Affect Mind and Dominate Mind belong to conversations, and a thrown lightsaber is an attack. Force Body and Mind Trick come from KOTOR II, and no script of KOTOR I can start what they do.
- For Force Push, Force Wave and Force Whirlwind the game itself decides who is thrown, with a saving throw. The check of this mod gets a die that agrees with it.
- A target that is held still rolls a saving throw of the game every few seconds to break free.
- The Battle Meditation powers do not make vitality come back faster while they roll a check, because no script of KOTOR I can do that. With "Original Force powers" they do.
- Enemies and companions roll the same way.
- LAST FIGHT shows each check of a power against an enemy. The screen shows your result when you use a power of the game on an enemy.

There are two settings for this under Options and Combat Mode. You can change them at any time, also in the middle of a game.

- **Use the Force checks**, on at first. Without it no power rolls such a check. The powers of this mod have fixed numbers then, and most of them never fail. The powers of the game work as the game made them.
- **Original Force powers**, off at first. It brings back the powers of the game as the game made them, with their saving throws and their own numbers. The powers of this mod keep their checks.

The description of each power on the abilities page says its target defense, what each result does, and what changes without the check. The menus of this mod show the words that fit your settings.

### Attack moves

An ability that is an attack is a move of its own. You press it once, and your character turns to the enemy, leaps to him if he is a few meters away, and strikes.

- **Double Attack** is two strikes, ready again after 10 seconds. **Triple Attack** is three, after 16 seconds. **Accelerated Strike** is four, once in every fight.
- **Sarlacc Sweep** and the other sweeps are a spin that hits everybody around you.
- **Mighty Swing**, **Falling Avalanche** and other heavy attacks are one big blow.
- Each strike is a real hit with your own weapon. It can miss, and it counts for the condition track.
- You stand still during a move. A blaster shoots instead of leaping. What the move looks like depends on your weapon.

### What you see

- **Stats.** Click on STATS on the character page: your condition, damage threshold, defenses, bonuses, second wind and points, and everything from this mod that runs on you, with what it does and how long it still lasts.
- **At the bottom of the screen** are the icons of what runs on you, with the seconds that are left.
- **Over the heads of others** are the icons of what runs on them. An enemy who is marked or weakened also has red brackets.
- **Every ability has a flash.** Talents that work on their own, such as Hunter's Mark, Deflect or Sneak Attack, show their name and icon over the one they worked on.

Some talents push an enemy more than one step down the condition track at once. One attack can move somebody three steps at most. Enemies have such talents, too.

### Power Attack, Critical Strike and Flurry

In Jedi Academy combat, these feats of the game work like this:

- With one lightsaber or sword, your style carries the feat: strong is Power Attack, medium is Critical Strike, fast is Flurry. Each swing in that style has it, and the attacks of this mod such as Double Attack too. During a fight, the feat that is working is written over the action bar.
- With two weapons, a double-bladed weapon or your fists, you choose the feat, on the action bar or with the key for the next feat attack. Until you choose one, none works.
- With a blaster, Power Blast, Rapid Shot and Sniper Shot work on the alternate or charged attack.
- kjk does not put these feats on the action bar by itself when a character has any power or ability, and with this mod everybody has one. Put them there once with the button Action bar on your abilities page.

### The last fight

Click on LAST FIGHT on the character page. On the left is everybody who fought: you, your companions and your enemies. Click on a name, then on ATTACKS, HITS TAKEN, BONUSES or BUILD. Click on an attack to see:

- the attack roll against the Defense of the target, or the roll against Will
- the damage: the dice, the weapon, Strength and your bonuses, and which talents and feats gave them
- what changed this one hit, such as Severing Strike or the damage reduction of the target
- steps down the condition track
- for a single blade, the feat of your style, such as Power Attack, and what it does to the attack and the damage

BONUSES also lists the feat attacks that you know and fit your weapon, and which one your style is using now. kjk does not tell a mod which feat you chose for two weapons, a double-bladed weapon or your fists, so there the page says only "when chosen". For a blaster it says "alternate attack".

Which rolls you see depends on how you fight. Attacks of this mod, such as Double Attack, always roll, and you see the roll. An ordinary swing or shot in Jedi Academy combat has no attack roll: when the blade touches, it hits, and Attack against Defense decides how much of the damage gets through. The page shows that share, but not swings that were parried or went past. In Classic combat the game rolls, and kjk does not tell a mod the number. The page shows what was needed, and the roll itself is in the game under Messages, Combat.

BUILD shows how somebody is made: classes and level, vitality, Force points, attributes, talents, feats and Force powers of this mod and of the game, and what they wear and hold. EARLIER and LATER scroll. It adds up Defense, Fortitude Defense, Will Defense, the Reflex save and the damage threshold line by line, with each talent and feat that counts. The numbers are from the moment of the fight when Defense was highest.

Some things kjk does not tell a mod:

- Armor, natural armor and the class bonus of the game are one number.
- What items, shields and Force powers of the game add to Defense is one number, "items, Force powers and all else of the game".
- The names of items come from a script that runs during the fight. If somebody dies at once, their gear can be missing.

The page keeps the last 500 attacks and 32 characters of one fight, until the next fight begins or you close the game or load a save.

### Enemies and other characters

Everybody whom you do not lead gets classes, talents, feats and sometimes Force powers of this mod, too. That happens when somebody is close enough for the first time. Nothing in the files of a character has to change, so it works for characters of other mods without a patch.

- **Class.** The mod looks at the class, the level, the weapon and the alignment that the game gives, and at words in the tag and the name. A dark Jedi becomes a Jedi and a Sith Apprentice, and from level 13 on perhaps a Sith Lord. A Sith assassin becomes an Assassin, a bounty hunter a Bounty Hunter and a captain an Officer.
- **Prestige classes** begin at level 8, as they do for you.
- **Minions** are people without a name. Only a third of their levels count, unless they are something special.
- **Animals, turrets and mines** have no class.
- **Vitality.** A character with a prestige class has a little more of it.
- **Abilities.** Enemies use them every 9 seconds or more, and less often when there are many of them. They cannot stop you for more than 2 seconds.
- **Bosses** have as many talents, feats and Force powers as a player of their level, up to 10 powers, and also more vitality and a second wind.
- **Elites** have a little less: about five sixths of the talents, four fifths of the feats and three quarters of the powers. They are those with the Force, those with a class such as Assassin, Bounty Hunter or Officer, and those whom the game itself does not call minions.
- **Common soldiers and thugs** whose levels all count have half the talents.

Two characters with the same class are not the same. To see the classes of somebody, open LAST FIGHT, click on the name and then on BONUSES. It also says how many talents, feats and powers of this mod somebody has. Each Force Training that somebody paid for costs a feat, so those with the Force have fewer feats.

The setting **Classes for enemies** has four steps: 0 for none, 1 for classes and talents without abilities, 2 for everything, and 3 for a hard game. A character keeps what it got, so a change of the setting counts for those whom you meet after it.

### The level of NPCs

The setting **NPC level** makes everybody outside your party up to 10 levels weaker or stronger than the game made them. With -2, an enemy of level 20 fights like one of level 18. Nobody goes below level 1. You find it under Options and Combat Mode.

- **What changes:** vitality, attack bonus, saving throws, the defense from the level, the damage threshold, half the level as damage, Use the Force, and the classes, talents, feats and powers of this mod.
- **What stays:** the experience you get, attributes, equipment, Force points, and the feats and Force powers that the game itself gave. kjk has no way for a mod to change the level itself, so the game's own screens still show the old one. LAST FIGHT shows the new one.
- **When it counts:** at once, also for those whom you have met already. Whoever is hurt stays as badly hurt as before. The dead stay dead.
- **Who is left out:** your party, and the fighters from the spawn menu, because you choose their level there.

If you want to remove this mod from a game in progress, set it to 0 first and let the enemies around you change back. Their vitality is a part of the save.

### Spawning fighters

Press the apostrophe key (') outside of a fight. In the menu you choose who appears, their level from 1 to 20, and how many, from 1 to 10. The menu remembers your last choice. You can change the key in Options, under Key Mapping.

- **Common fighters:** Sith Trooper, Thug, Mercenary, Mandalorian.
- **Elites:** Sith Officer, Bounty Hunter, Dark Jedi, Sith Assassin, Gladiator, War Droid.
- **Bosses:** Sith Lord, Jedi Master, Mandalorian Champion, Crime Lord.
- **Beasts:** Kath Hound, Rancor.
- **Mixed squads:** Sith patrol, Sith strike team, Mandalorian squad, a gang, and a Sith Lord with guards.

They appear in front of you and attack after about two seconds. They get classes, talents, feats and powers for their level like everybody else, and better weapons at levels 8 and 15. They give no experience and leave nothing behind. Another line of the menu sends everybody away who came from it and is still in the area.

## What is different from the book

- A hit has to deal more than the damage threshold, and in the book it only has to reach it. kjk does not say which touches of a blade belong to one swing, so what the same attacker does with the same weapon or power within a quarter of a second counts as one hit. Each blaster bolt counts alone.
- Most hits in Jedi Academy combat are much smaller than at a table. If the condition track moves too rarely for you, turn off the setting **Only a single hit counts**. Then a hit only has to reach the threshold, and small hits add up to it until nothing has hit the character for 10 seconds. The setting **Small hits add up (seconds)** changes that time.
- These are the talents of the core rulebook and 13 trees of the later books. Those for vehicles and starships are not here.
- Feats for vehicles, starships and single species are not here, and neither are those for details of the rules that this game does not have. Some very similar feats and powers are one here.
- The technician is not a class of the book, so its list of bonus feats is my own. The list of the soldier is close to the book and not exact.
- Many of these work in a simpler way than in the book, because this game has no turns and no grid.
- An ability has a time to wait and not a kind of action. What works once in an encounter works once in every fight.
- The feats and the Force powers of the game are still here, but you learn them with the points of this mod.
- The game has room for 512 feats and powers each. The mod uses nearly all of the room for powers, so another mod that adds many powers may not fit.
- The list of powers on the abilities page also shows some talents that work on their own, and a few lines called "Saga points: a note of the mod". The mod counts with those. You cannot use them.
- Recovery takes time and no actions.
- The second wind comes back with time and not once a day.
- Skills, Force points and vitality at the first level are still those of the game.
- The screen where you make your character still has only the soldier, the scout and the scoundrel. kjk does not let a mod change that.
- A Jedi can take the talents of all the Jedi trees, and it does not matter which kind of Jedi he is.
- A new class gives you all of its first feats, and not only one. The bonuses of several classes to saving throws add up. For the damage threshold only the best one counts.
- What is on the pages about Elite Trooper, Officer, Assassin and Military Engineer in the wiki could not be read when this was made. Those four are written from memory, and their features may differ from the book. The Shaper is not here, because only Yuuzhan Vong can be one.
- What prestige classes need is simpler than in the book, and also from memory. Features about starships, wealth, contacts and organizations became something that helps in a fight or with skills. A prestige class goes on after its last level in the book, but its feature stops growing at the tenth level.
- You can come back to a base class about ten times and to a prestige class four times. The screen says when there is no way back left. Choosing a class and then not taking the level uses up one of them.
- The character screen has room for two classes. The others count, and the tabs of the talent menu show all of them.

## Settings

In the game, open Options and then Combat Mode. You can turn off each rule there, and change how long the recovery and the second wind take. The key for starting over is under Controls.

**How much of the level counts for Defense** goes from 0% to 100% in steps of 5, and starts at 75%. It works for you, your companions and everybody else, at once and also in the middle of a game. 100% is the rule of the book. The bonus of the class, armor, attributes, talents and the damage threshold do not change. Whoever has armor that is better than the level keeps it.

## What you need

- Star Wars: Knights of the Old Republic
- Star Wars: Knights of the Old Republic II. kjk lends some feats, powers and icons of it to KOTOR I, and this mod uses them.
- [kjk](https://github.com/kjk-engine/kjk), made and tested with version 0.26.0-rc.4

Existing saves work, but levels that you already have stay as they were. Levels in a fourth class from before version 1.0 give points that buy talents of any class you have. If you want to choose them again, see Starting over. You keep all the feats and powers that you have, also those beyond what the new rules would give you, and get new points from your next levels on. A new game has all of the rules from the start.

## Install

Unpack the folder into `%APPDATA%\kjk\mods`, and add these lines to the end of `%APPDATA%\kjk\profiles\default-k1.toml`:

```toml
[[layers]]
name = "saga-edition-k1"
kind = "mod_folder"
path = '..\mods\saga-edition-k1'
enabled = true
```

Set `enabled = false` to turn the mod off. If you have other mods for KOTOR I that are folders like this one, put this one last.

## Change it

The rules are in `src/rules.c`, the feats and talents in `records/feats.rec.toml`, the classes in `records/classes.rec.toml`, and the words on the screen come from `src/view.c`. `build.sh` builds both with clang 18 and wasm-ld. The fighters and the lines of the spawn menu come from `src/saga_spawn.py`. Run `python3 src/saga_spawn.py k1 .` in this folder after a change to it. The saving throws are in `override/cls_st_*.2da`.

`override/nwscript.nss` is the list of functions of KOTOR I, a file of BioWare, with a few functions of KOTOR II at the end. kjk needs it to build the scripts. Take it out if you publish this folder.

This is a fan project. It is not connected with Lucasfilm or Wizards of the Coast, and it has no text from the books.
