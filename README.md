# Saga Edition Rules for KOTOR I

This mod brings rules of the tabletop game Star Wars Saga Edition to the first KOTOR: its fights, its classes, and its feats and talents. It works in Classic combat and in Jedi Academy combat.

## What changes

- **Condition track.** A hit that reaches your damage threshold makes you worse at everything: first by 1, then by 2, 5 and 10. After that you are helpless and fall down for a moment. The same happens to your enemies. There is no pause between two steps, and small hits that follow each other add up.
- **Damage threshold.** It is 10, plus your level, your Constitution modifier and the bonus of your class. Large creatures have 5 more, and larger ones 10.
- **Recovery.** You get one step better every 6 seconds.
- **Defense.** It counts your level or your armor, whichever is higher.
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

### The last fight

Click on LAST FIGHT on the character page. On the left is everybody who fought: you, your companions and your enemies. Click on a name, then on ATTACKS, HITS TAKEN or BONUSES. Click on an attack to see:

- the attack roll against the Defense of the target, or the roll against Will
- the damage: the dice, the weapon, Strength and your bonuses, and which talents and feats gave them
- what changed this one hit, such as Severing Strike or the damage reduction of the target
- steps down the condition track

Which rolls you see depends on how you fight. Attacks of this mod, such as Double Attack, always roll, and you see the roll. An ordinary swing or shot in Jedi Academy combat has no attack roll: when the blade touches, it hits, and Attack against Defense decides how much of the damage gets through. The page shows that share, but not swings that were parried or went past. In Classic combat the game rolls, and kjk does not tell a mod the number. The page shows what was needed, and the roll itself is in the game under Messages, Combat.

The page keeps the last 500 attacks and 32 characters of one fight, until the next fight begins or you close the game or load a save.

### Enemies and other characters

Everybody whom you do not lead gets classes, talents, feats and sometimes Force powers of this mod, too. That happens when somebody is close enough for the first time. Nothing in the files of a character has to change, so it works for characters of other mods without a patch.

- **Class.** The mod looks at the class, the level, the weapon and the alignment that the game gives, and at words in the tag and the name. A dark Jedi becomes a Jedi and a Sith Apprentice, and from level 13 on perhaps a Sith Lord. A Sith assassin becomes an Assassin, a bounty hunter a Bounty Hunter and a captain an Officer.
- **Prestige classes** begin at level 8, as they do for you.
- **Minions** are people without a name. Only a third of their levels count, unless they are something special.
- **Animals, turrets and mines** have no class.
- **Vitality.** A character with a prestige class has a little more of it.
- **Abilities.** Enemies use them every 9 seconds or more, and less often when there are many of them. They cannot stop you for more than 2 seconds.
- **Bosses** have one more talent and ability, more vitality and a second wind.

Two characters with the same class are not the same. To see the classes of somebody, open LAST FIGHT, click on the name and then on BONUSES.

The setting **Classes for enemies** has four steps: 0 for none, 1 for classes and talents without abilities, 2 for everything, and 3 for a hard game. A character keeps what it got, so a change counts for those whom you meet after it.

## What is different from the book

- Small hits add up to the damage threshold until nothing has hit the character for 10 seconds, because most hits in Jedi Academy combat are much smaller than at a table. There is a setting for this.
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

The rules are in `src/rules.c`, the feats and talents in `records/feats.rec.toml`, the classes in `records/classes.rec.toml`, and the words on the screen come from `src/view.c`. `build.sh` builds both with clang 18 and wasm-ld. The saving throws are in `override/cls_st_*.2da`.

`override/nwscript.nss` is the list of functions of KOTOR I, a file of BioWare, with a few functions of KOTOR II at the end. kjk needs it to build the scripts. Take it out if you publish this folder.

This is a fan project. It is not connected with Lucasfilm or Wizards of the Coast, and it has no text from the books.
