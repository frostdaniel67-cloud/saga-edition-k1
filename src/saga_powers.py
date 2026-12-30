"""The words about all Force powers: what the menus show (src/powers.h), and the descriptions on the abilities page
(text/strings.toml and records/powers.rec.toml). Run it in the folder of the mod after a change here, and build again.
The numbers are those of src/force.h, src/talents.h and override/sge_power.nss, so change both."""
import re, textwrap
def n(x): return '%d'%x if x*4%2 else ('%.1f'%x).rstrip('0').rstrip('.')
def t(s,unit=' seconds'): return [n(s*f)+unit for f in (1,1.25,1.5)]
DEF={'R':'Reflex (the Defense on the character page)','F':'Fortitude (10 and the saving throw)','W':'Will (10 and the saving throw)','S':'none, but a Strength check of the target'}
SHORT={'S':'Strength','R':'Reflex','F':'Fortitude','W':'Will'}
class P:
    """what it does, whom it has to beat, and the steps: [(label, effect)]"""
    def __init__(s,what,against,steps,note=''): s.what,s.against,s.steps,s.note=what,against,steps,note
def foe(what,d,below,meets,five=None,ten=None,note=''):
    st=[('Below it',below),('Meets it',meets)]
    if five: st+=[('5 above',five),('10 above',ten)]
    return P(what,d,st,note)
def own(what,below,full,five,ten,note=''): return P(what,None,[('Below 15',below),('15',full),('20',five),('25',ten)],note)
def dmg(w,half=True,extra=''): return ('half damage' if half else 'nothing', 'full damage'+extra,'125% damage'+extra,'150% damage'+extra)
def dur(s): a=t(s); return a
def selfdur(what,s,note=''): a=dur(s); return own(what,n(s*.5)+' seconds',a[0],a[1],a[2],note)
def game(k1):
    G={}
    hd='1d6 for each of your levels'+(', at most 10d6' if k1 else '')
    ev='' if k1 else ' Evasion turns half damage into none.'
    G[10]=own('Heals everybody in your party within 15 meters who is no droid: 5 points plus your level, Wisdom and Charisma modifiers.','half','all of it','125%','150%')
    G[28]=own('Heals everybody in your party within 15 meters who is no droid: %d points plus your level, Wisdom and Charisma modifiers. It also cures poison, whatever you roll.'%(10 if k1 else 15),'half','all of it','125%','150%')
    G[134]=own('Heals everybody in your party within 15 meters who is no droid: 15 points plus twice your level and your Wisdom and Charisma modifiers. It also ends poison and stun, whatever you roll.','half','all of it','125%','150%')
    v='+%d to all attributes and saving throws for your party within 30 meters.%s The result decides how long.'
    G[22]=selfdur(v%(2,''),20); G[33]=selfdur(v%(3,' Poison does nothing to them.'),20); G[36]=selfdur(v%(5,' Poison does nothing to them.'),20)
    if k1:
        G[42]=selfdur('You take 15 less damage from each hit of cold, fire, sound or electricity. The result decides how long.',120)
        G[40]=selfdur('Your party takes 15 less damage from each hit of cold, fire, sound, electricity or blasters, and poison does nothing to them. The result decides how long.',120)
    else:
        G[42]=selfdur('You take 6 less damage from each hit of cold, fire, sound, electricity or blasters. With Force Chain, so do others who have it. The result decides how long.',120)
        G[40]=selfdur('Your party takes 12 less damage from each hit of cold, fire, sound, electricity or blasters. The result decides how long.',120)
    G[133]=selfdur('Your party takes 20 less damage from each hit of cold, fire, sound, electricity or blasters. The result decides how long.',120)
    for r,m,s in ((135,4,30),(136,8,45),(137,15,60)):
        G[r]=selfdur('You take %d less damage from each blow that slashes, pierces or bludgeons.%s The result decides how long.'%(m,'' if k1 else ' With Force Chain, so do others who have it.'),s)
    regen='' if k1 else ' Vitality also comes back faster.'
    G[138]=selfdur('+2 to attack, damage and Will for everybody in your party who is no droid.%s The result decides how long.'%regen,20)
    for r,m,d in ((139,2,10),(140,4,15)):
        G[r]=P('+%d to attack, damage and Will for your party, but not droids.%s They have it for 10 seconds with a result below 15, or 20, or 25 from 20 on, or 30 from 25 on. Enemies within %d meters have -%d instead, if the same result meets their defense.'%(m,regen,d,m),'W',[('Below it','nothing'),('Meets it','20 seconds'),('5 above','25 seconds'),('10 above','30 seconds')])
    # against enemies
    hold='Does nothing to those who cannot be stunned.'
    G[46]=foe('Stuns an enemy.','F','half speed and -4 to Defense for 9 seconds',*['stunned for '+x for x in t(9)])
    G[29]=foe('Holds an enemy still.','F','half speed and -4 to Defense for 12 seconds',*['held for '+x for x in t(12)])
    G[44]=foe('Holds an enemy and all enemies within 10 meters of it, but not droids. One roll, and each compares its own defense.','F','half speed and -4 to Defense for 12 seconds',*['held for '+x for x in t(12)])
    G[16]=foe('An enemy cowers in fear and does nothing.','W','nothing',*t(6))
    G[30]=foe('An enemy and all enemies within 5 meters of it cower in fear and do nothing. Not droids.','W','nothing',*t(12))
    G[31]=foe('An enemy and all enemies within 10 meters of it cower in fear and do nothing. Not droids.','W','nothing',*t(12 if k1 else 18))
    G[45]=foe('An enemy has half its speed and -2 to attack, Defense and Reflex saving throws.','W','nothing',*t(30))
    G[43]=foe('Lightning strikes an enemy: %s.%s'%(hd,ev),'R',*dmg(''))
    G[35]=foe('Lightning strikes all enemies in a line of 17 meters in front of you: %s.%s'%(hd,ev),'R',*dmg(''))
    G[25]=foe('Lightning strikes an enemy and all enemies within 12 meters of it: %s. They lose as many Force points.%s'%(hd,ev),'R',*dmg(''))
    G[23]=foe('Throws an enemy back: damage equal to your level. Then it is stunned for 2 seconds. Large ones only take the damage.%s'%ev,'R','half damage, and it stands','full damage, and thrown back','125% damage, and thrown back','150% damage, and thrown back')
    G[26]=foe('Throws back all enemies within 15 meters: damage of one and a half times your level. Then they are stunned for 6 seconds. Large ones only take the damage.%s'%ev,'R','half damage, and they stand','full damage, and thrown back','125% damage, and thrown back','150% damage, and thrown back')
    G[27]=foe('Whirls an enemy around for %d seconds: a third of your level in damage every 2 seconds. Other enemies within 5 meters are thrown back if you meet their defense. Not large ones.'%(9 if k1 else 12),'R','nothing','full damage','125% damage','150% damage')
    G[50]=foe('Chokes an enemy for 6 seconds: two thirds of your level in damage, three times. Not droids.','F',*dmg('',False))
    G[9]=foe('Chokes an enemy for 6 seconds: two thirds of your level in damage, three times. Then -4 to Constitution, Strength and Dexterity, 24 seconds in all. Not droids.','F',*dmg('',False))
    G[32]=foe('Chokes an enemy for 6 seconds and takes half of its full vitality. Not droids.','F','damage equal to your level','half of its vitality','62% of its vitality','75% of its vitality')
    if k1:
        G[7]=foe('Poisons an enemy, which also has half its speed, until somebody cures it. Not droids, and not those who are poisoned already.','F','nothing','poisoned. A better result does no more')
        G[38]=foe('A strong poison for an enemy, which also has half its speed, until somebody cures it. Not droids, and not those who are poisoned already.','F','nothing','poisoned. A better result does no more')
    else:
        G[7]=foe('Poisons an enemy, which loses attributes and has half its speed. Not droids, and not those who are poisoned already.','F','nothing',*t(21))
        G[38]=foe('A strong poison for an enemy, which loses attributes fast and has half its speed. Not droids, and not those who are poisoned already.','F','nothing',*t(12))
    G[15]=foe('Drains an enemy: 1d4 for each of your levels, at most 10d4, and you heal as much. Not droids.%s'%ev,'F',*dmg(''))
    G[11]=foe('Drains all enemies within 12 meters: 1d4 for each of your levels, at most 10d4, and you heal as much as all of them lose. Not droids.%s'%ev,'F',*dmg(''))
    mine='' if k1 else ' It also sets off enemy mines%s.'
    G[47]=foe('Damage equal to your level to a droid, and stunned for 12 seconds.%s%s'%('' if k1 else ' It also sets off weak enemy mines.',ev),'R','half damage and not stunned',*['%s damage and stunned'%x for x in ('full','125%','150%')])
    G[12]=foe('Damage equal to your level to a droid and all enemy droids within 5 meters of it, and stunned for 12 seconds.%s%s'%('' if k1 else ' It also sets off enemy mines.',ev),'R','half damage and not stunned',*['%s damage and stunned'%x for x in ('full','125%','150%')])
    G[13]=foe('1d6 damage for each of your levels to a droid and all enemy droids within 6 meters of it, and stunned for 12 seconds.%s%s'%('' if k1 else ' It also sets off enemy mines.',ev),'R','half damage and not stunned',*['%s damage and stunned'%x for x in ('full','125%','150%')])
    G[48]=foe('Ends these powers on an enemy: Force Aura and Shield, Force and Knight Valor, Burst of Speed and Knight Speed, Force Resistance, Energy Resistance, and the first two Force Barriers.','W','nothing','they end. A better result does no more')
    G[19]=foe('Ends the powers that protect or strengthen an enemy, the master powers and Force Immunity too.','W','nothing','they end. A better result does no more')
    G[153]=foe('Takes 20 Force points from an enemy and gives them to you, and never less than the power costs. Not droids.','W','10 points','20 points','25 points','30 points')
    for r,m in ((154,20),(155,30)):
        G[r]=foe('Takes up to %d Force points from every enemy within 10 meters and gives them to you, with what the power costs. Not droids.'%m,'W','%d points'%(m/2),*[n(int(m*f))+' points' for f in (1,1.25,1.5)])
    for r,w,k in ((159,'all enemies in a cone of 20 meters in front of you',1),(160,'all enemies in a cone of 20 meters in front of you',2),(161,'all enemies within 12 meters',3)):
        G[r]=foe('You scream at %s: %dd6 damage, and -%d to all their attributes for 30 seconds. Not droids.%s'%(w,1+2*k,2*k,ev),'F','half damage, attributes as before','full damage and -%d'%(2*k),'125%% damage and -%d'%(2*k),'150%% damage and -%d'%(2*k))
    for r,m,w in ((173,10,'The nearest fallen member of your party stands up'),(174,25,'All fallen members of your party stand up'),(175,50,'All fallen members of your party stand up')):
        G[r]=own('%s with %d vitality points. Not droids. They always stand up, and the result decides with how much.'%(w,m),*[n(int(m*f))+' points' for f in (.5,1,1.25,1.5)])
    if not k1:
        for r,p in ((150,50),(151,40),(152,30)):
            G[r]=selfdur('Your Force powers take %d%% of their cost from your vitality and %d%% from your Force points. The result decides how long.'%(p,p),30)
        G[181]=foe('Distracts somebody, so that you can sneak past. Not droids and beasts.','W','nothing',*t(30))
        G[182]=foe('Distracts a beast, so that you can sneak past.','W','nothing',*t(30))
        G[200]=foe('An enemy fights at your side. Only one at a time, and any other is distracted instead. Not droids and beasts.','W','nothing',*t(30))
        G[184]=foe('A beast fights at your side. Only one at a time, and any other is distracted instead.','W','nothing',*t(30))
        for i in range(6): G[144+i]=foe('All enemies within 15 meters have -%d to attack and Will. Not droids.'%(i+1),'W','nothing',*t(45))
        for i in range(6): G[167+i]=selfdur('+%d to attack, damage and Will for everybody in your party who is no droid. The result decides how long.'%(i+1),45)
        for i in range(3):
            k=i+1
            G[164+i]=selfdur('+%d to Strength, +%d to Fortitude and Will, %s%d more vitality for each level, and -%d to Defense. You cannot be held or slowed, and each kill makes your damage higher. The result decides how long.'%(2*k,k,'' if i==0 else '%d more attack%s in each round, '%(i,'s'*(i>1)),k,2*k),30+15*i)
        for i,(m) in enumerate((2,2,4)):
            a='+%d to attack, damage and Will for the one who uses it and friends nearby.'%m
            G[141+i]=selfdur(a+' The result decides how long.',20) if i==0 else P(a+' Their enemies within %d meters have -%d if the result meets their defense.'%(5+5*i,m),'W',[('Below it','nothing'),('Meets it','20 seconds'),('5 above','25 seconds'),('10 above','30 seconds')])
        G[176]=selfdur('You see living beings through walls. The result decides how long.',20)
        G[177]=foe('Lifts an enemy, crushes it and drops it: 1d10 damage for each of your levels. Those who cannot be crushed take nothing.','F','crushed, but half damage','full damage','125% damage','150% damage')
        G[270]=selfdur('Poison does nothing to you. The result decides how long.',240)
    # without a check
    sp='No Use the Force check: it always works.'
    N={}
    N[8]=('You move twice as fast and have +2 to Defense for 36 seconds.',sp)
    N[34]=('You move twice as fast, have +4 to Defense and one more attack in each round, for 36 seconds.',sp)
    N[37]=('You move twice as fast, have +4 to Defense and two more attacks in each round, for 36 seconds.',sp)
    N[18]=('+2 to Defense and all saving throws for 20 seconds. That also makes your Fortitude, Reflex and Will harder to beat.',sp)
    N[24]=('+4 to Defense and all saving throws for 20 seconds. That also makes your Fortitude, Reflex and Will harder to beat.',sp)
    N[17]=('+6 to Defense and all saving throws for 20 seconds. That also makes your Fortitude, Reflex and Will harder to beat.',sp)
    N[41]=('Force powers have a harder time with you for 60 seconds: +5 to your Fortitude, Reflex and Will Defense against every Use the Force check.','No check of your own: it always works.')
    N[20]=('Force powers have a much harder time with you for 60 seconds: +10 to your Fortitude, Reflex and Will Defense against every Use the Force check.','No check of your own: it always works.')
    N[6]=('You can change the mind of weak people in conversations, with lines that begin with Force Persuade. It is no power for a fight.','No Use the Force check: the conversation decides.')
    N[14]=('You can change the mind of most people in conversations, with lines that begin with Force Persuade. It is no power for a fight.','No Use the Force check: the conversation decides.')
    N[49]=('You throw your lightsaber at an enemy who is at least 5 meters away: 1d6 damage for every two of your levels.','No Use the Force check: this is an attack with the lightsaber.')
    N[4]=('You throw your lightsaber at up to three enemies. The first is at least 5 meters away, and the others within 5 meters of the last: 1d6 damage for every two of your levels.','No Use the Force check: this is an attack with the lightsaber.')
    N[162]=('You can turn shots aside without a lightsaber. It is always on.','No Use the Force check: it works when somebody shoots at you.')
    N[163]=('You can turn shots aside without a lightsaber and send them back, with +3 to those rolls. It is always on.','No Use the Force check: it works when somebody shoots at you.')
    if k1:
        for r,p in ((150,50),(151,40),(152,30)):
            N[r]=('Your Force powers take %d%% of their cost from your vitality and %d%% from your Force points, for 30 seconds.'%(p,p),sp)
        N[181]=('Distracts somebody for 30 seconds, so that you can sneak past. Not droids.','No Use the Force check in KOTOR I: the target rolls a Will saving throw against 5 plus your level, Wisdom and Charisma modifiers.')
    else:
        N[180]=('Switches on the best Force Speed, Force Armor and Valor powers that you know, all at once.','No Use the Force check of its own.')
    return G,N
def wrap(s,extra=None):
    w=textwrap.wrap(s,90,break_long_words=False)
    if extra: w.append(extra)
    return w
def long_of(p):
    s=p.what+'\n\n'
    s+=('Target defense: %s'%DEF[p.against] if p.against else 'Target defense: none. Your Use the Force result decides.')+'\n\nUse the Force result:'
    for a,b in p.steps: s+='\n'+a+': '+b
    if p.note: s+='\n'+p.note
    return s
NO='nothing, and the Force points are gone'
def dc(what,d,first,steps,note='',none=NO):
    """steps from the lowest result on, 5 points apart"""
    return P(what,d,[('Below %d'%first,none)]+[(str(first+5*i),s) for i,s in enumerate(steps)],note)
def add(a,b,k=4): return ['%dd6'%(a+b*i) for i in range(k)]
def share(v,k=3,s='+'): return [s+str((v*(50+50*i)+99)//100) for i in range(k)]
def each(f,*vs): 
    k=len(vs[0]); return [f%tuple(v[i] for v in vs) for i in range(k)]
LV=' Your level is added to the dice.'
OWN={
'force_disarm':foe('You pull at the weapon of an enemy.','R','nothing','-6 to attack and -4 damage for 8 seconds. A better result does no more'),
'force_slam':foe('You smash all enemies within 10 meters to the ground, for 4d6 damage plus your level.','F','half damage, and they stand','full damage, and they fall down. A better result does no more'),
'move_object':dc('You lift an enemy and drop it, and it falls down. You also need 15 or more.'+LV,'W',15,add(2,2,5),'It takes nothing if you do not reach its defense.'),
'force_blast':dc('A ball of air and rubble hits an enemy. You also need 15 or more.'+LV,'R',15,add(2,1),'It takes nothing if you do not reach its defense.'),
'repulse':P('You push all enemies within 10 meters away from you. Each rolls a d20 with Strength and its base attack bonus against your result, and large ones add 5 or 10.','S',[('Below it','nothing'),('Meets it','it falls down. A better result does no more')]),
'kinetic_combat':dc('The Force swings a second blade for you: two blows against an enemy within 10 meters, which roll to attack as always.',None,20,['two blows. A better result does no more']),
'negate_energy':dc('You scatter what is shot at you, for 6 seconds.',None,15,['each attack does less damage by half of your result, and by 30 at most']),
'combustion':foe('You set the air around an enemy on fire: 4d6 damage plus your level.','F','nothing','full damage, and half of it again after 3 seconds. A better result does no more'),
'convection':dc('Your skin glows with heat, and you deal more damage for 15 seconds.',None,15,each('%s damage',share(4,4))),
'cryokinesis':foe('You draw the heat out of an enemy.','F','nothing','half speed and -3 to attack for 8 seconds. A better result does no more'),
'technometry':dc('You feel how a machine works: a bonus to Computer Use, Repair, Security and Persuade for a minute.',None,15,share(8)),
'malacia':foe('You upset the balance of an enemy who is no droid.','F','nothing','one step down the condition track. A better result does no more'),
'obscure':foe('You cloud the mind of an enemy who is no droid.','W','nothing','-6 to attack for 12 seconds. A better result does no more'),
'morichro':foe('An enemy with half of its vitality or less, who is no droid, falls into a deep sleep.','F','nothing','asleep for 20 seconds. A better result does no more'),
'battle_strike':dc('The Force guides your next blows for 6 seconds.',None,15,each('%s to attack and %s damage',share(3),share(4))),
'farseeing':dc('You see them coming. The whole party has a bonus to Defense for 20 seconds.',None,15,share(2)),
'prescience':dc('A flash of insight: a bonus to Defense for 6 seconds.',None,15,share(5)),
'shatterpoint':dc('You see where an enemy will break: -6 to Defense, and it cannot block your blows.',None,25,['6 seconds','8 seconds','10 seconds','12 seconds']),
'surge':dc('You leap forward, faster and with more Defense, for 5 seconds.',None,10,each('%s%% speed and %s to Defense',share(80),share(2))),
'cloak':dc('Light bends around you.',None,15,['half of the attacks against you miss for 12 seconds. A better result does no more']),
'crucitorn':dc('You push the pain away. It ends the penalties on you, moves you up the condition track, and helps all your saving throws for 15 seconds.',None,15,['1 step and +1','2 steps and +2','3 steps and +3','4 steps and +4']),
'rebuke':dc('You throw a power back into their faces: a bonus to all saving throws for 8 seconds, and so to your Fortitude and Will Defense.',None,15,share(8)),
'vital_transfer':dc('The member of your party who needs it most heals 10 points and more for your level.',None,15,['10 plus twice your level','10 plus three times your level','10 plus four times your level']),
'enlighten':dc('You share what you see. The whole party has a bonus to attack, Defense and saving throws for 20 seconds.',None,15,['+1','+1','+2','+2']),
'inspire':dc('Hope fills your friends: the whole party has a bonus to attack and saving throws for 15 seconds.',None,20,share(2,4)),
'force_light':dc('You are a light in the dark and burn an enemy. Only half the damage to those who are not on the dark side.'+LV,None,20,add(3,1)),
'hatred':dc('Your hate rolls over all enemies within 10 meters. They also have -2 to attack for 8 seconds.'+LV,None,15,add(2,1)),
'memory_walk':dc('An enemy who is no droid lives through its worst memory: 2d6 damage plus your level, and it is stunned. You also need 20 or more.','W',20,['2 seconds','4 seconds','6 seconds','8 seconds'],'It takes nothing if you do not reach its defense.'),
'thought_bomb':foe('A wave of madness hits all enemies within 10 meters: 5d6 damage plus your level.','W','nothing','full damage and one step down the condition track. A better result does no more'),
'lightning_burst':foe('Lightning jumps to all enemies within 10 meters: 3d6 damage plus your level.','R','half damage','full damage and one step down the condition track. A better result does no more'),
'corruption':dc('A bolt of the dark side: damage, half of it again after 3 seconds, and -3 to all saving throws for 10 seconds. You also need 15 or more.'+LV,'F',15,add(2,1),'5 above the defense: a quarter of the damage once more after 6 seconds. Nothing below it.'),
'dark_rage':dc('You let go for 12 seconds. You always have -2 to Defense then.',None,15,each('%s to attack and %s damage',share(3),share(5))),
'saber_swarm':dc('Three fast cuts, which roll to attack as always. The result decides how much of your weapon damage each one deals.',None,20,['70%','80%','90%','100%']),
'falling_avalanche':dc('You jump and bring the blade down in one blow, which rolls to attack as always. The result decides how much of your weapon damage it deals.',None,15,['200%','250%','300%','350%']),
'sarlacc_sweep':dc('Your blade goes all the way around and cuts all enemies within 10 meters. You also need 15 or more, and a lightsaber.'+LV,'R',15,add(2,1),'Nothing to those whose defense you do not reach.'),
'disarming_slash':dc('You strike at the hand of an enemy. You also need 15 or more, and a lightsaber.','R',15,['2d6 damage plus your level, and -5 to attack for 6 seconds. A better result does no more'],'It takes nothing if you do not reach its defense.'),
'barrier_of_blades':dc('Your blade is everywhere: a bonus to Defense for 5 seconds. You need a lightsaber.',None,15,share(6)),
'circle_of_shelter':dc('Your friends stand behind your blade: the whole party has a bonus to Defense for 8 seconds. You need a lightsaber.',None,20,share(3)),
'makashi_riposte':dc('You turn a blow aside and answer it, for 6 seconds. You need a lightsaber.',None,15,each('%s to Defense and %s damage',share(3),share(4))),
}
def menu(p,cost=''):
    who={'S':'Against their Strength check. ',None:'Your result, against no defense. '}.get(p.against) or 'Against %s Defense. '%SHORT[p.against]
    s=p.what+' '+who+'; '.join((a[0].lower()+a[1:] if i else a)+': '+b.replace(', and the Force points are gone','') for i,(a,b) in enumerate(p.steps))+'.'+(' '+p.note if p.note else '')+cost
    return s.replace('. A better result does no more.','. More does not help.')

LIGHT={10,12,13,17,18,22,24,28,29,33,36,44,46,47,134,135,136,137,173,174,175,180}|set(range(167,173))
DARK={7,9,11,15,16,25,30,31,32,35,38,43,45,50,153,154,155,159,160,161,177}|set(range(144,150))|{164,165,166}
ARMOR={8,11,15,17,18,19,20,22,24,25,33,34,35,36,37,38,41,43,44,48,138,139,140,153,154,155,173,174,175}|set(range(144,150))|set(range(167,173))
SABER={4,49}
LABELS={4:'LIGHT_SABER_THROW_ADVANCED',6:'AFFECT_MIND',7:'AFFLICTION',8:'SPEED_BURST',9:'CHOKE',10:'CURE',11:'DEATH_FIELD',12:'DROID_DISABLE',13:'DROID_DESTROY',14:'DOMINATE',15:'DRAIN_LIFE',16:'FEAR',17:'FORCE_ARMOR',18:'FORCE_AURA',19:'FORCE_BREACH',20:'FORCE_IMMUNITY',22:'FORCE_VALOR',23:'FORCE_PUSH',24:'FORCE_SHIELD',25:'FORCE_STORM',26:'FORCE_WAVE',27:'FORCE_WHIRLWIND',28:'HEAL',29:'STASIS',30:'HORROR',31:'INSANITY',32:'KILL',33:'KNIGHT_VALOR',34:'KNIGHT_SPEED',35:'LIGHTNING',36:'MASTER_VALOR',37:'SPEED_MASTERY',38:'PLAGUE',40:'RESIST_ENERGY_2',41:'RESIST_FORCE',42:'RESIST_ENERGY_1',43:'SHOCK',44:'MASS_STASIS',45:'SLOW',46:'STUN',47:'DROID_STUN',48:'SUPRESS_FORCE',49:'LIGHT_SABER_THROW',50:'WOUND',
133:'MASTER_ENERGY_RESISTANCE',134:'MASTER_HEAL',135:'FORCE_BARRIER',136:'IMPROVED_FORCE_BARRIER',137:'MASTER_FORCE_BARRIER',138:'BATTLE_MEDITATION_PC',139:'IMPROVED_BATTLE_MEDITATION_PC',140:'MASTER_BATTLE_MEDITATION_PC',141:'BAT_MED_ENEMY',142:'IMP_BAT_MED_ENEMY',143:'MAS_BAT_MED_ENEMY',150:'FORCE_BODY',151:'IMPROVED_FORCE_BODY',152:'MASTER_FORCE_BODY',153:'DRAIN_FORCE',154:'IMPROVED_DRAIN_FORCE',155:'MASTER_DRAIN_FORCE',159:'FORCE_SCREAM',160:'IMPROVED_FORCE_SCREAM',161:'MASTER_FORCE_SCREAM',162:'FORCE_REPULSION',163:'FORCE_REDIRECTION',164:'FURY',165:'IMPROVED_FURY',166:'MASTER_FURY',173:'REVITALIZE',174:'IMPROVED_REVITALIZE',175:'MASTER_REVITALIZE',176:'FORCE_SIGHT',177:'FORCE_CRUSH',180:'FORCE_ENLIGHTENMENT',181:'MIND_TRICK',182:'BEAST_TRICK',184:'BEAST_CONFUSION',200:'CONFUSION',270:'BREATH_CONTROL'}
ROMAN=['I','II','III','IV','V','VI']
for i in range(6): LABELS[144+i]='CRUSH_OPPOSITION_'+ROMAN[i]; LABELS[167+i]='INSPIRE_FOLLOWERS_'+ROMAN[i]
OTHER={164:['Sith Marauder'],165:['Level 5 Sith Marauder','Fury'],166:['Level 9 Sith Marauder','Fury','Improved Fury']}
for i in range(1,6):
    OTHER[144+i]=['Level %d Sith Lord'%(1+4*i)]+['Crush Opposition '+x for x in ROMAN[:i]]
    OTHER[167+i]=['Level %d Jedi Master'%(1+4*i)]+['Inspire Followers '+x for x in ROMAN[:i]]
NAMES_OF={}
def head(r,needs):
    s='Light Side Power' if r in LIGHT else 'Dark Side Power' if r in DARK else 'Universal Power'
    l=OTHER.get(r)
    if l is None and needs: l=[re.sub('^Needs level 0*','Character Level ',x) for x in needs.split(', ')]
    if l and l!=['Character Level 1']: s+='\nPrerequisites:\n'+'\n'.join(l)
    if r in ARMOR: s+='\n\nRestricted By Armor'
    if r in SABER: s+='\n\nRequires Lightsaber'
    return s+'\n\n'
def quote(s): return '"'+s.replace('\\','\\\\').replace('"','\\"').replace('\n','\\n')+'"'
OFF='With the setting "Original Force powers", or without "Use the Force checks", this power works as the game made it: %s.'
def main(where='.'):
    p=lambda f: where+'/'+f
    text=open(p('text/strings.toml'),encoding='utf-8').read()
    k1='game = "k1"' in open(p('mod.toml'),encoding='utf-8').read()
    feats=open(p('src/feats.h'),encoding='utf-8').read()
    block=feats[feats.index('NEEDS[ENTRIES]'):]
    rows=[int(x) for x in re.findall(r'^    \{\d+, (\d+), ',block[:block.index('\n};')],re.M)]
    most=dict((a,int(b)) for a,b in re.findall(r'(FIRST_POWER|\bENTRIES) = (\d+)',feats))
    rows=rows[most['FIRST_POWER']-most['ENTRIES']:]
    words=open(p('src/words.h'),encoding='utf-8').read()
    game_words=re.findall(r'\{\d+, \d+, "[^"]*", "([^"]*)"\}',words[words.index('GAME['):])[-len(rows):]
    needs=dict(zip(rows,game_words))
    G,N=game(k1)
    # The powers of this mod.
    menus=[]
    for key,power in OWN.items():
        m=re.search(r'^a_%s = "Force power\\n\\n(.*?)\\n\\nAbility: (.*?)"$'%key,text,re.M)
        body,cost=m.group(1),m.group(2)
        cost,_,old=cost.partition('\\n\\nWithout "Use the Force checks": '.replace('"','\\"'))
        old=old or body
        new='Force power\n\n'+long_of(power)+'\n\nAbility: '+cost+'\n\nWithout "Use the Force checks": '
        text=text[:m.start()]+'a_%s = '%key+quote(new)[:-1]+old+'"'+text[m.end():]
        menus.append(wrap(menu(power,' C'+cost[1:])))
    assert re.findall(r'^f_(\w+) = ',text,re.M)[re.findall(r'^f_(\w+) = ',text,re.M).index('force_disarm'):][:39]==list(OWN)
    # Those of the game.
    lines,recs=[],[]
    for r in sorted(set(G)|set(N)):
        if k1 and r not in rows: continue
        s=head(r,needs.get(r,''))
        if r in G:
            g=G[r]
            s+=long_of(g)+'\n\n'+OFF%('with its own numbers, and with a saving throw instead of this result where it allows one' if g.against else 'always with the full effect, and without a roll')
            menu_words=wrap(menu(g))
        else:
            s+='\n\n'.join(N[r])
            if r in (20,41): s+=' Against a power that makes no such check, the attacker has to beat %d and your level with a d20 and its own.'%(15 if r==20 else 10)
            menu_words=wrap(' '.join(N[r]))
        lines.append('g_%d = %s'%(r,quote(s)))
        recs.append((r,r in G))
        if r in rows: menus.append((r,menu_words))
    text=re.sub(r'\n# The Force powers of the game.*?\n# End of the Force powers\n','\n',text,flags=re.S)
    if '\n[' in text[8:]: raise SystemExit('strings.toml has another table')
    text=text.rstrip('\n')+'\n# The Force powers of the game. Written by src/saga_powers.py.\n'+'\n'.join(lines)+'\n# End of the Force powers\n'
    open(p('text/strings.toml'),'w',encoding='utf-8',newline='\n').write(text)
    game_id='k1' if k1 else 'tsl'
    out='# The Force powers of the game. Written by src/saga_powers.py. Those that make a Use the Force check\n# have the script sge_power, and with the setting "Original Force powers" that starts the script of the game.\n'
    for r,does in recs:
        out+='\n[[records]]\nrecord = "%s:2da/spells/FORCE_POWER_%s"\n[records.fields]\n'%(game_id,LABELS[r])
        if does: out+='impactscript = "sge_power"\n'
        out+='spelldesc = "@saga-edition.g_%d"\n'%r
    open(p('records/powers.rec.toml'),'w',encoding='utf-8',newline='\n').write(out)
    order=dict(x for x in menus if isinstance(x,tuple))
    table=[x for x in menus if isinstance(x,list)]+[order[r] for r in rows]
    h='// Written by saga_powers.py. What the menus say about each Force power with a Use the Force check: first those\n// of this mod, from F_FORCE_DISARM on, and then those of the game, from FIRST_POWER on.\n'
    h+='enum { OWN_POWERS = %d, POWER_LINES = 5 };\nstatic const char *const POWER_WORDS[OWN_POWERS + ENTRIES - FIRST_POWER][POWER_LINES] = {\n'%len(OWN)
    for w in table:
        assert len(w)<=5,w
        h+='    {'+', '.join(quote(x) for x in w+['']*(5-len(w)))+'},\n'
    h+='};\n// Powers of the game that never make a check, in the same order.\nstatic const u8 NO_CHECK[ENTRIES - FIRST_POWER] = {'+', '.join('01'[r in N] for r in rows)+'};\n'
    open(p('src/powers.h'),'w',encoding='utf-8',newline='\n').write(h)
    return k1,G,N,rows,needs
if __name__=='__main__': main()
