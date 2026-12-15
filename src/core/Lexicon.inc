R"LEX(
# SpellScribe's phrase library (core/Scribe.cpp parses it). One block per concept:
#   words:   words in a spell's name or description that bring the concept in
#   kind:    harm | self | other | ally | summon | any   (who the spell's targets are)
#   scene:   openers, said before the command        ("In winter's bite, ...")
#   image:   things the incantation names or speaks to ("Anu's ember, burn bright")
#   rise:    what an image or the spell itself does   ("let ... take flight")
#   strike:  what is done to a target                 ("sear my foe")
#   target:  targets for this concept (else by kind)
#   say:     whole clauses; {image} is filled in       ("turn my flesh to {image}")
# Lists are separated by ';'. Every phrase must say what the spell does (no storm in a ward).

@arcane
kind: any
scene: By Magnus' light; Through the weave of stars; From Aetherius above; With words of power; In the old tongue; Where magicka flows; By the Eye of Magnus
image: power; the arcane light; the weave; magicka; the old words
rise: answer; awaken; take shape; bend to my will; flow through me
strike: bind; touch; shape

@fire
words: fire; flame; flames; burn; burning; inferno; ember; embers; blaze; magma; molten; lava; pyre; ash; ashes; scorch; incinerate; firebolt; fireball; immolate; combust; cinder; fiery
kind: harm
scene: In ember's glow; Through veils of flame; From the forge of Magnus; With searing breath; Where cinders fly; By Anu's burning light; In the furnace heart; Beneath a burning sky; With fire's might
image: the red flame; Anu's ember; a tongue of fire; the burning heart; living fire; the ashen storm; the pyre
rise: burn; blaze; ignite; burn bright; rage and roar; take flame; flare and spread; burn the night; leap and devour
strike: consume; devour; scorch; sear; burn; engulf

@frost
words: frost; ice; icy; cold; freeze; frozen; freezing; blizzard; snow; winter; chill; glacial; glacier; hail; rime; frostbite
kind: harm
scene: In winter's bite; Through the frozen veil; From the northern wastes; With breath of ice; Where the cold winds wail; Beneath a frozen moon; In the heart of winter; By Kynareth's cold breath
image: winter's fang; the frozen wind; a spear of ice; the breath of winter; the northern cold; the white storm; the glacier
rise: freeze; take hold; bite deep; fall like snow; turn to ice; howl and grip; take flight
strike: freeze; numb; chill; grip; pierce

@shock
words: shock; lightning; storm; thunder; spark; sparks; arc; bolt; electric; static; tempest; thunderbolt; voltage; crackling
kind: harm
scene: In thunder's roar; Through crackling skies; From the storm above; With lightning's might; Where the storm clouds gather; By Kynareth's tempest; In a flash of light; Beneath the raging sky
image: the storm; lightning's spear; thunder's voice; the crackling sky; the tempest; the living spark
rise: strike; crack and roar; split the sky; leap and arc; flash and burn; rend the air; strike as one
strike: strike; shatter; rend; scorch; shock

@poison
words: poison; venom; venomous; toxic; toxin; acid; acidic; plague; disease; rot; miasma; blight; noxious; corrosive
kind: harm
scene: In venom's kiss; Through bitter mists; From the fen's black heart; With poisoned breath; Where the nightshade grows; In the plague's shadow
image: venom; the black mist; bitter rot; nightshade's kiss; the miasma
rise: seep and spread; corrupt; fester; take root; creep within
strike: poison; sicken; corrupt; wither; blight

@sun
words: sun; solar; sunlight; holy; divine; radiant; radiance; sacred; dawn; sunfire; purify; smite; righteous; blessed
kind: harm
scene: In Magnus' blaze; By the light of Aetherius; From the dawn's first fire; With Stendarr's mercy; Where the sun is born; In holy light; By Arkay's grace
image: the dawn; Magnus' fire; holy light; the burning sun; sunfire; the light of Aetherius
rise: shine; blaze; burn away the dark; rise and cleanse; purge; descend
strike: purge; cleanse; burn; smite; banish
target: the dead; the restless dead; the unclean; the undying

@shadow
words: shadow; shadows; dark; darkness; umbral; night; dusk; gloom; shade; twilight; eclipse; nocturnal; obscure; murk
kind: any
scene: In shadow's veil; Through the falling dark; From Nocturnal's cloak; With the dusk's embrace; Where no light reaches; Beneath the starless sky; In the hour of dusk
image: the shadow; the dark; Nocturnal's veil; the dusk; the night; the gloom
rise: fall; deepen; creep and spread; swallow the light; cloak the world; gather
strike: shroud; blind; swallow; cloak

@void
words: void; abyss; abyssal; oblivion; daedric; chaos; rift; portal; dimension; planar
kind: any
scene: Through the veil; From Oblivion's gate; From the depths of the void; By the black gate; Beyond the mortal plane; In the name of Oblivion; Across the void; From the abyss below
image: the void; Oblivion; the black gate; the daedric realms; the veil; the abyss
rise: open; answer; part; tear open; yawn wide; pour forth
strike: bind; call; seize

@summon
words: summon; summons; conjure; conjures; atronach; familiar; dremora; servant; minion; call forth
kind: summon
scene: Through the veil; From Oblivion's gate; Across the void; Beyond the mortal plane; By the bond of my blood; By my word and will; From the realms beyond
image: a servant of Oblivion; the daedric thrall; my bound servant; a spirit of the void; my sworn servant
rise: come forth; answer my call; heed my summons; take form; serve me now; cross the veil; stand at my side

@raise
words: reanimate; reanimates; raise; raised; zombie; zombies; corpse; corpses; dead body; undeath; revenant; necromancy; necromantic; skeleton; skeletal; lich; draugr; resurrect
kind: summon
scene: From the cold earth; Beyond death's door; From the grave's embrace; In death's silence; By the necromancer's art; From the barrow's dark; Where the dead lie waiting
image: cold flesh; the fallen; lifeless bones; the restless dead; the silent dead; the barrow's sleepers
rise: rise; wake; rise again; stand once more; serve once more; walk again; heed me
say: dead, rise and serve; bones, stand again; the grave gives back its own

@undead
words: undead; turn undead; repel; vampire; vampires; ghost; ghosts; wraith; spectre
kind: harm
scene: In Stendarr's name; By the light of Arkay; With holy wrath; From the dawn's pure fire; Where the dead must rest; By Arkay's law
image: restless dead; the unclean; the grave-born; the undying
rise: flee; return to dust; rest; turn and flee; fall to ash; break and scatter
strike: turn; banish; repel; break
target: the dead; the restless dead; the unclean; the undying

@heal
words: heal; heals; healing; mend; restore; restores; regenerate; regeneration; renew; vitality; close wounds
kind: self
scene: By Mara's grace; In Kynareth's breath; With mending light; Through Stendarr's mercy; By the light of Aetherius; Where life renews; In Mara's embrace
image: the mending light; Mara's grace; the breath of life; healing warmth; living light
rise: mend the flesh; flow; flow anew; close the wounds; make whole; renew the body; knit torn flesh
strike: mend; heal; restore; renew; soothe

@ward
words: ward; wards; shield; barrier; protect; protection; aegis; bulwark; guard; deflect; absorb spells; spell absorption
kind: self
scene: By Stendarr's shield; In Julianos' wisdom; With hands of light; Before the onslaught of spells; Against all sorcery; By Mara's watch
image: the ward; a shield of light; the bulwark; warding light; the aegis
rise: stand; hold fast; shield me; turn the spell aside; endure; hold firm
strike: shield; guard; shelter; protect

@armor
words: armor; armour; flesh; skin; hide; harden; toughness
kind: self
scene: By the strength of stone; As mountains stand; Like iron forged; In the deep earth's patience
image: stone; iron; the mountain
rise: harden; stand firm; turn the blade; endure
strike: harden; guard; steel
target: this flesh; my skin; my hide
say: turn my flesh to {image}; skin of {image}; let {image} be my hide

@oak
words: oak; oakflesh; bark; wood; wooden
kind: self
scene: In the oak's endurance; As the old oak stands; By the forest's patience
image: oak; the old oak; living bark

@iron
words: iron; ironflesh; steel; metal
kind: self
scene: Like iron forged; In the forge's heat; As cold iron
image: iron; cold iron; forged steel

@ebony
words: ebony; ebonyflesh; obsidian
kind: self
scene: With ebony's might; In black ebony; By the black ore's strength
image: ebony; black ebony; the dark ore

@dragon
words: dragon; dragonhide; dovah; dragonscale; wyrm; dragons
kind: any
scene: By the dragon's scales; In the dovah's hide; With dragonblood; As the old wyrms endured
image: dragon scale; the dovah's hide; wyrm scale; dragonfire

@weapon
words: bound; blade; sword; bow; axe; battleaxe; dagger; mace; weapon; arrow; arrows; quiver; spear
kind: self
scene: From the void; By Oblivion's forge; Through the veil; In the daedric forge; With spectral steel
image: spectral steel; the void-forged blade; daedric steel; the bound weapon
rise: take form; take shape; come to my hand; be forged; answer my grasp

@bind
words: paralyze; paralysis; paralyzes; paralyse; root; rooted; immobilize; still; bind; binding; entrap; ensnare; stun; petrify
kind: harm
scene: In stone's embrace; By chains unseen; With the weight of mountains; Where all motion dies; By the law of stillness
image: unseen chains; stillness; the binding; the stone's grip
rise: hold; take hold; grip; never yield; fall still
strike: bind; still; seize; hold; root

@fear
words: fear; frighten; frightens; terror; terrify; dread; demoralize; rout; panic; horror; nightmare
kind: harm
scene: In dread's embrace; From the dark of nightmares; With a voice of terror; Where shadows whisper; By Vaermina's dreams
image: terror; dread; the nightmare; cold fear
rise: take hold; grip their hearts; spread; whisper; drive them off
strike: terrify; haunt; scatter; break; daunt

@calm
words: calm; pacify; pacifies; peace; soothe; harmony; tranquil; tranquility; charm
kind: harm
scene: In Mara's peace; Through quiet dreams; With a gentle word; Where anger sleeps; By Dibella's grace
image: peace; stillness; quiet; sleep
rise: settle; soothe; quell the rage; spread its quiet; lull them
strike: soothe; calm; quiet; still; lull

@frenzy
words: frenzy; fury; rage; enrage; madness; mayhem; berserk; insanity; chaos; madden
kind: harm
scene: In Sheogorath's madness; Through a red haze; With burning rage; Where reason dies
image: madness; rage; blood-fury; the red haze
rise: rage; take hold; burn within; spread like fire
strike: madden; enrage; inflame; turn

@courage
words: courage; rally; call to arms; inspire; valor; bravery; morale; heroism; battle cry; embolden
kind: ally
scene: In Talos' name; With a warrior's heart; Under banners raised; Where heroes stand; By Shor's hall
image: courage; valor; the battle-cry; the warrior's heart
rise: rise; burn; stand fast; ring out
strike: embolden; rally; steel; inspire
target: my allies; these hearts; my kin

@invisible
words: invisible; invisibility; unseen; vanish; disappear; conceal; concealment; cloaked; hidden; fade; stealth; camouflage
kind: self
scene: In Nocturnal's shadow; Through the unseen way; With silent steps; Where eyes cannot follow; Like smoke on the wind
image: the shadow; the veil; the unseen; Nocturnal's cloak
rise: hide me; take me; enfold me; carry me unseen
strike: hide; veil; cloak; shroud
target: my form; this flesh

@silence
words: muffle; silent; silence; quiet; hush; sneak; noise; footsteps
kind: self
scene: In silence deep; With feather steps; Where no sound wakes; Soft as falling snow
image: silence; the hush; the quiet
rise: fall; settle; still my steps; hold its breath
strike: muffle; hush; quiet
target: my steps; my tread

)LEX"
R"LEX(@sight
words: detect; detects; sense; senses; see; sight; vision; eye; eyes; reveal; clairvoyance; night eye; perception; aura; perceive; foresight; scry; scrying
kind: self
scene: With the eyes of Azura; Through the veil of night; By Julianos' wisdom; In the inner eye; Where secrets hide
image: the inner eye; true sight; Azura's eye
rise: open; see true; show the way; pierce the dark
strike: reveal; unveil; uncover
target: the hidden; the unseen; what lies beyond

@mind
words: mind; dream; dreams; illusion; mental; psychic; thought; thoughts; confuse; confusion; delusion; phantasm; mesmerize; hypnotic
kind: harm
scene: Through dreams; In Azura's twilight; With a whispered word; Where thought is woven; In the hall of mirrors
image: the dream; the mind; illusion; the whisper; the phantasm
rise: bend; obey; drift; take hold; unravel
strike: beguile; bend; cloud; ensnare; confound

@motion
words: telekinesis; pull; push; levitate; levitation; speed; haste; swift; swiftness; quicken; teleport; blink; dash; leap; jump; feather; slow fall
kind: self
scene: With unseen hands; By the will of Mundus; Where weight is nothing; On the wind's back
image: unseen hands; my will; the pull; the swift wind
rise: rise; move; come to me; fly; carry me
strike: lift; pull; move; draw

@time
words: slow time; temporal; chronal; stasis; time stop; timestop
kind: any
scene: In Akatosh's name; Through the river of time; Where moments linger; By the Dragon of Time
image: time; the hour; the moment; the river of time
rise: slow; linger; stand still; obey
strike: slow; stay; hold

@earth
words: earth; stone; rock; rocks; quake; earthquake; boulder; ground; granite; tremor; stoneflesh; crystal; crystals
kind: harm
scene: By the mountain's bones; From the deep stone; Where the earth stands; In the roots of the world
image: stone; the mountain; the deep earth; the living rock
rise: rise; tremble; stand firm; break and shatter
strike: crush; shatter; bury; break
say: turn my flesh to {image}

@water
words: water; tide; tidal; rain; flood; torrent; sea; ocean; aqua; waterbreathing; drown; drowning
kind: any
scene: From the deep tide; Through the rising waves; Where the waters run; Beneath the dark sea; By the river's will
image: the tide; the deep; the wave; the dark water
rise: rise; surge; flow; crash; carry me
strike: drown; sweep away; engulf

@wind
words: wind; gale; gust; tornado; cyclone; air; aero; breeze; whirlwind; hurricane; vortex
kind: harm
scene: On the northern wind; Through the howling gale; By Kynareth's breath; Where the four winds meet
image: the gale; the wind; the storm wind; the whirlwind
rise: howl; rise; sweep; scatter; spin and roar
strike: scatter; hurl; sweep; batter

@soul
words: soul; souls; soul trap; soulgem; soul gem; essence
kind: harm
scene: By the soul's last breath; In the stone's embrace; Where souls are bound; At death's threshold
image: the soul; the gem; the black stone; the fleeing soul
rise: be bound; be held; enter the stone; find no rest
strike: bind; trap; seize; claim

@star
words: star; stars; astral; cosmic; celestial; constellation; nova; supernova; stellar; meteor; comet; heavens; aetherius
kind: harm
scene: Beneath the falling stars; From the Aetherial sea; Through the constellations; By the light of distant stars; From the heavens' vault
image: starlight; the falling star; the astral fire; the heavens; the comet
rise: fall; shine; burn; descend; blaze across the sky
strike: strike; smite; scorch; shatter

@moon
words: moon; moons; lunar; masser; secunda; moonlight; lunaris
kind: any
scene: Beneath the twin moons; By Secunda's light; In Masser's glow; When the moons rise
image: moonlight; the pale moon; Secunda's light; Masser's eye
rise: shine; rise; wax; fall
strike: bathe; touch; strike

@blood
words: blood; bloody; crimson; vampiric; sanguine; hemomancy; bleed; bleeding; siphon
kind: harm
scene: By the blood's command; In the crimson tide; Through the veins of night; With a blood oath
image: blood; the crimson tide; the life-blood; the red river
rise: flow; boil; answer; spill; obey
strike: drain; bleed; claim

@death
words: death; deathly; necrotic; decay; wither; withering; withers; doom; grave; dying; reaper; corruption; desecrate; desecration
kind: harm
scene: By the touch of death; From the grave's cold breath; Where life withers; In the shadow of the grave
image: death; decay; the cold grave; necrotic shadow; the reaper's touch
rise: wither; rot; claim them; spread; take its due
strike: wither; decay; claim; blight

@drain
words: drain; drains; leech; siphon; steal; devour life; life drain; absorb health; absorbs health
kind: harm
scene: With a hungry hand; Through the thread of life; By the leech's art
image: hunger; the drain; the leech; the hungry dark
rise: feed; flow to me; drink deep
strike: drain; drink; leech; devour

@curse
words: weaken; weakness; curse; cursed; hex; jinx; frailty; vulnerability; sap; enfeeble; debilitate
kind: harm
scene: By the hex of old; With a bitter word; Where strength fails; Under a black star
image: the curse; the hex; weakness; frailty
rise: take hold; linger; cling; spread
strike: curse; weaken; hex; blight; sap

@nature
words: nature; root; roots; vine; vines; thorn; thorns; plant; plants; bloom; forest; spriggan; kynareth; briar; moss
kind: any
scene: By Kynareth's green hand; Where roots run deep; In the wild's embrace; Beneath the old trees
image: the roots; the thorns; the wild; the green
rise: grow; bloom; take root; twist and bind
strike: bind; entangle; ensnare

@light
words: candlelight; magelight; lantern; illuminate; illuminates
kind: self
scene: In the deep dark; With a little star; Where shadows flee; In the lantern's hour
image: a little star; the wandering light; the lantern; the glow; the orb
rise: shine; follow me; show the way; burn bright; cling and glow

@cure
words: cure; cures; cleanse; purge; purify; disease; poison cure
kind: self
scene: With cleansing light; By Mara's mercy; Through Stendarr's hand
image: cleansing light; purity; the clean flame
rise: cleanse; purge; wash clean; burn away the sickness
strike: cleanse; purge; purify

@banish
words: banish; banishes; dispel; expel; exorcise; unsummon; return to oblivion
kind: harm
scene: By the law of Mundus; In Stendarr's name; With the breaking word
image: the breaking word; the binding law
rise: begone; return to Oblivion; be cast out; break the bond
strike: banish; dispel; expel; unmake

@cloak
words: cloak; cloaks; mantle; wreathed; wreathes
kind: harm
rise: wrap me; enfold me; swirl around me; ring me round
strike: surround; enfold
target: all who near me; all who draw near

@rune
words: rune; runes; glyph; sigil; trap; mine; ward circle
kind: harm
scene: Upon this ground; Where my enemies tread; Graven in light; Writ in the stone
image: the rune; the sigil; the glyph
rise: lie in wait; sleep until they tread; mark this ground; wait unseen; wake beneath them

@wall
words: wall; walls; barricade; rampart; line
kind: harm
scene: Upon this line; Across their path; Between us and them
image: the wall; the rampart; the barrier
rise: rise; bar the way; hold the line; stand tall

@change
words: transmute; transform; transformation; change; alter; alteration; shape; reshape; polymorph; equilibrium; convert; mutate
kind: any
scene: By Julianos' law; Through the shaping word; As Mundus changes; By the pattern of the world
image: the pattern; the shaping; the world; the law of change
rise: change; turn; bend; be remade; shift
strike: transmute; reshape; change; remake
)LEX"
