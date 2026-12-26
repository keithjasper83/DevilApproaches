#!/usr/bin/env python3
"""Generate Devil Approaches 600-second / 40x15s intro cinematic package."""
from __future__ import annotations
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "cinematics" / "intro"
OUT.mkdir(parents=True, exist_ok=True)

FPS = 24
SHOT_SEC = 15
FRAMES_PER_SHOT = FPS * SHOT_SEC  # 360

WORLD_STYLE = (
    "Dark gothic subterranean civilization, eroded stratified charcoal basalt and warm ash-slate limestone, "
    "obsidian veins, pitted forged black iron, heavy suspended chains, damp soot-stained ribbed masonry, "
    "physically based cinematic lighting with realistic micro-roughness, ember magma orange-red rim light "
    "contrasted sparsely against cold desaturated blue-violet Nether fissures, drifting ash, adult mature horror tone, "
    "UHD 16:9 photoreal 3D render, original fictional architecture and iconography, zero modern or borrowed symbols."
)

CAST_DESC = {
    "C01": "C01 (the dungeon master): lone dark cloaked sovereign figure seen in hard backlit silhouette from behind, static regal posture overlooking vast subterranean depths",
    "C02": "C02 (veteran commander): 225 cm broad-shouldered subterranean warrior in segmented pitted black iron armor, diagonal healed cleave scar across left brow and cheek, weathered cloak, heavy flanged war-halberd",
    "C03": "C03 (archivist): 240 cm tall gaunt angular scholar in layered ash-slate vestments over skeletal black-iron harness, carrying curved brass glyph-caliper staff, austere cold demeanor",
    "C04": "C04 (overseer): 145 cm compact hunched worker-caste foreman in heavy stitched soot-stained leather apron, iron helmet rim, carrying cracked brass oil mining lamp casting warm amber light",
    "C05": "C05 (captured Nether envoy): 205 cm slender scarred humanoid in fractured obsidian-slate armor veined with cold desaturated blue-violet ember cracks, asymmetric broken left horn stub, iron restraint chains",
    "C06": "C06 (the Devil): colossal 18-to-24 meter upper torso silhouette of an ancient horned sovereign concealed behind smoke, ash, and a towering spiked wrought-iron portcullis gate suspended on massive vertical chains, molten crimson-orange backlight silhouetting sweeping curved horns and vast shadowed chest",
}

NEG_CONSTRAINTS = (
    "No cartoon or stylized plastic shading, no neon fantasy glow, no real-world religious iconography, "
    "no copyrighted or recognizable franchise armor/creatures, no extra limbs or malformed fingers, "
    "no floating teeth or horns, no costume swaps, no teleporting or frame flicker, "
    "no unrequested text overlays or malformed AI lettering, no burned-in subtitles, no modern hardware."
)

# (id, act, loc, cast, assets, lighting, lens, movement, beat, action, handoff, dialogue_speaker, dialogue_text, sfx, music_cue)
SHOTS = [
    ("S01", 1, "loc_great_chasm", [], ["ENV_LIMESTONE_WALL_MOD_01"], "Pitch black fading into distant ember chasm haze, sparse ash backlight", "24mm f/4", "Slow descending crane", "Fade into colossal underground chasm", "0-5s absolute dark with deep sub-bass rumble; 5-15s descending crane reveals sheer stratified basalt cliffs, massive distant hanging chains, faint orange ember vein glowing miles below", "Follow rising ember cluster toward lit mining gallery", None, None, "Hollow wind resonance, distant chain creak", "Sub-bass drone + single bowed contrabass"),
    ("S02", 1, "loc_mining_cavern", ["C04"], ["ENV_LIMESTONE_WALL_MOD_01", "CHR_C04_OVERSEER_MASTER"], "Warm amber oil lanterns cutting through damp slate dust", "35mm f/2.8", "Slow lateral dolly", "Reveal living ore extraction at believable scale", "0-6s picks strike stratified limestone wall, sparks and dust fall; 6-11s C04 directs Delver workers hauling jagged ore chunks; 11-15s raw vein ore drops heavily into iron rail cart", "Track ore cart rolling into dark claimed corridor", "C04", "Keep the seam braced. Gold buys stone; stone buys tomorrow.", "Iron pick strikes, wet grit crumble, cart rumble", "Sparse pulse joins contrabass"),
    ("S03", 1, "loc_claim_corridor", ["C04"], ["ENV_LIMESTONE_WALL_MOD_01", "CHR_C04_OVERSEER_MASTER"], "Alternating pools of brazier fire and damp soot shadow", "28mm f/4", "Low tracking push behind cart", "Active claim corridor showing subterranean society", "0-5s heavy ore cart clatters across flagged claimed tiles beneath ribbed arches; 5-10s workers mortaring walls and passing carrying baskets; 10-15s cart approaches iron-banded doorway of Treasury", "Cart rolls past treasury threshold", None, None, "Iron wheels on stone, echoing hammers, muttered caste cadence", "Low ostinato builds industry rhythm"),
    ("S04", 1, "loc_treasury_throne", ["C01"], ["ENV_LIMESTONE_WALL_MOD_01"], "Warm coin glint contrasting towering deep crimson throne backlight", "35mm f/2.8", "Push across bullion scales then tilt upward", "Gold deposited under silent distant command", "0-6s weighed ingots and gold coins dumped into barred vault cages; 6-11s clerk marks slate ledger; 11-15s camera tilts up through tall archway to distant backlit silhouette of C01 on high dais", "Hard audio bridge of heavy pen gates slamming", None, None, "Heavy metal coin pour, iron gate latch, distant chime", "Measured brass swell, restrained imperial tone"),
    ("S05", 1, "loc_animal_pen", [], ["ENV_LIMESTONE_WALL_MOD_01"], "Dim spore-lamp moisture sheen over wet gravel pens", "40mm f/2.8", "Handheld-steady slow pan", "Subterranean livestock feeding cycle", "0-5s blind chasm livestock crowd iron hurdles around wooden trough; 5-10s keeper pours wet fungal slurry and bucket of spring water; 10-15s worker hoists covered ration basket and turns toward exit", "Follow worker carrying ration basket down hall", None, None, "Low wet grunts, iron fence rattle, slurry splash", "Muted woodwind-like dark drone, organic dampness"),
    ("S06", 1, "loc_feed_hall", [], ["ENV_LIMESTONE_WALL_MOD_01"], "Smoky hearth amber light against soot-dark ceiling ribs", "32mm f/2.8", "Tracking glide past long stone benches", "Asymmetric species eating; ration tension visible", "0-5s ration basket set onto butcher slab beside cauldron; 5-10s hunched Delvers and massive armored Ironclads eat separate diets side by side; 10-15s two creatures glare over scarce meat portion before heavy boots cut the noise", "Cut sharply on heavy armored footsteps", None, None, "Steam hiss, ceramic clatter, low growl, iron boot thud", "Taut minor drone holds beneath clatter"),
    ("S07", 1, "loc_training_chamber", ["C02"], ["CHR_C02_COMMANDER_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Harsh side brazier rim lighting kicking off flying sand", "50mm f/2.2", "Medium-wide orbit settling tight on C02", "C02 drills defender unit with lethal precision", "0-6s C02 deflects heavy iron dummy blow and counters with clean halberd sweep; 6-11s Ironclad trainee adjusts stance; 11-15s C02 pauses mid-breath as fine grit vibrates across his pauldron", "C02 tilts head toward faint subterranean tremor", "C02", "Steel bends before masonry does. Again.", "Heavy weapon impact, leather creak, low rock groan", "Tight percussive pulse stops abruptly"),
    ("S08", 1, "loc_training_chamber", ["C02"], ["CHR_C02_COMMANDER_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Raking orange torchlight exposing drifting dust plumes", "85mm f/2.0", "Macro rack focus from iron chain to falling dust", "Tremor dismissed prematurely", "0-5s iron ring and ceiling chain sway subtly, shedding soot; 5-10s warning bell trembles without ringing; 10-15s distant foreman waves alarm lantern down—dust stream match-cuts directly into Archive", "Match-cut falling dust straight into C03's archive", "C02", "Settlement noise. Back to the line.", "Fine pebble trickle, vibrating iron hum", "High dissonant string harmonic enters"),
    ("S09", 1, "loc_archive", ["C03"], ["CHR_C03_ARCHIVIST_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Cold pale dust-shaft light cutting ink-black vaulted stacks", "50mm f/2.0", "Slow axial push-in toward ancient tablet", "C03 deciphers an ancient angular glyph", "0-6s dust drifts past tall slate shelves; 6-11s C03 runs brass glyph-caliper over cracked pre-cataclysm basalt tablet; 11-15s tight push onto angular crown-fracture symbol etched deeply in stone", "Graphic match-cut on angular glyph geometry", "C03", "This mark is older than every hold beneath the crust.", "Brass caliper scrape, parchment rustle, quiet breath", "Sparse glassy choir texture fades in"),
    ("S10", 1, "loc_deep_excavation", ["C04"], ["CHR_C04_OVERSEER_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Warm mining lamp hitting cold newly-exposed basalt seam", "35mm f/2.8", "Low over-the-shoulder reveal behind C04", "Matching symbol exposed in deeper excavated rock", "0-5s pick strikes fresh basalt face; 5-10s slab splits away revealing the exact angular crown-fracture glyph carved cleanly into smooth obsidian; 10-15s C04 raises brass lamp close as faint cold light answers beneath seam", "Follow lamp forward as rock collapses into void", "C04", "Hold picks. Nobody touches that seam.", "Sharp stone fracture, hollow cavity echo", "Choir note drops half-step into dread"),
    ("S11", 1, "loc_ancient_threshold", ["C04"], ["CHR_C04_OVERSEER_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Stark cold desaturated blue-violet seam light meeting warm amber lamp", "24mm f/4", "Steadicam glide through freshly opened crack", "Corridor opens onto unfamiliar pre-cataclysm chamber", "0-6s C04 steps carefully across rubble threshold; 6-11s lamp warmth dies against towering smooth obsidian ribs bathed in pale violet mineral haze; 11-15s camera frames vast damaged hall ahead", "Follow C04's gaze up toward ruined monument", None, None, "Echoing crunch of gravel, faint crystalline hum", "Cold ambient shimmer replaces industrial pulse"),
    ("S12", 1, "loc_ancient_chamber", ["C04"], ["CHR_C04_OVERSEER_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Underlit cold violet haze piercing soot darkness", "28mm f/2.8", "Slow upward tilt across broken colossal sculpture", "Remnants of fallen earlier empire discovered", "0-6s fallen iron banners and shattered horned stone effigy tower over tiny C04; 6-11s weathered chisel marks echo ancient empire craft; 11-15s camera locks on cracked sculpted eye socket flaring faint cold ember", "Match sculpted eye to opening hairline rupture", None, None, "Deep stone creak, distant wind rush inside void", "Sub-bass swelling heartbeat begins"),
    ("S13", 1, "loc_ancient_chamber", ["C04"], ["CHR_C04_OVERSEER_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Flickering blue-violet fissure overpowering dying amber lantern", "35mm f/4", "Locked-off static frame building claustrophobic pressure", "Hairline Nether rupture splits the chamber floor", "0-5s hairline crack rips across obsidian floor venting ash downward; 5-10s pressure wave snaps wooden shoring behind C04 and workers scramble back; 10-15s fissure widens vertically into raw bleeding Nether seam", "Hold exact fixed framing as breach tears open", "C04", "Back! Seal the drift—now!", "Sub-sonic pressure boom, splintering timber, gravel hiss", "Tense dissonant brass clusters swell"),
    ("S14", 2, "loc_ancient_chamber", [], ["ENV_LIMESTONE_WALL_MOD_01"], "Violent strobing violet breach rim light against choking dust", "24mm f/4", "Low whip-stabilized pull back as chaos erupts", "First hostile Nether attackers emerge", "0-6s jagged silhouetted limbs and Rift Hounds spill out of fissure; 6-11s retreating worker loses mining lamp which rolls spinning on flagstones; 11-15s horn/iron alarm reverberates up shaft toward command", "Alarm echo carries seamlessly to command room", None, None, "Clattering claws, guttural screech, loud iron alarm bell", "Violent percussion hits, aggressive low strings"),
    ("S15", 2, "loc_guard_post", ["C02"], ["CHR_C02_COMMANDER_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Emergency crimson-orange wall braziers flaring bright", "40mm f/2.5", "Fast push-in then sweeping turn following C02", "C02 receives breach report and mobilizes defense", "0-5s breathless scout slams hand on map table as alarm clangs overhead; 5-10s C02 grabs war-halberd and strikes bell-chain release; 10-15s C02 strides briskly down corridor barked orders echoing", "Follow C02 through armed corridor into gatehouse", "C02", "Lock the bulkhead. Ironclads on the choke—no loose flanks.", "Alarm chain crash, heavy armor stride, shouting echo", "Driving martial percussion launches"),
    ("S16", 2, "loc_gatehouse", ["C02"], ["CHR_C02_COMMANDER_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Stark orange-amber forge reflection against oiled iron portcullis", "28mm f/4", "Low symmetrical frame looking down kill-corridor", "Defenders assemble; mechanical gates slam shut", "0-6s counterweight chains haul secondary iron portcullis down with thunderous clang; 6-11s Ironclad shields lock shoulder-to-shoulder across narrow 200 cm doorway; 11-15s bolts draw back revealing ember smoke ahead", "Cut directly through opening gate slit to combat", None, None, "Massive iron chain winch, slamming gate, locking spears", "Heavy brass horn stabs over marching snare"),
    ("S17", 2, "loc_deep_excavation", ["C02"], ["CHR_C02_COMMANDER_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Clashing warm torch amber and cold violet breach sparks", "35mm f/2.8", "Kinetic lateral tracking across choke-point battle", "Multi-role creature combat in excavation chamber", "0-5s Ironclad brutes absorb furious Rift Hound lunge on locked shields; 5-10s Cinder Arbalest bolts hiss over shoulders skewering attackers; 10-15s C02 advances brutally through thick coal-smoke wielding halberd", "C02 vanishes momentarily inside swirling smoke bank", None, None, "Crossbow twang, shield crunch, steel scrape, beast roar", "Full dark orchestral combat cue peaks"),
    ("S18", 2, "loc_deep_excavation", ["C02", "C05"], ["CHR_C02_COMMANDER_MASTER", "CHR_C05_ENVOY_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Dying violet glow fading beneath hot debris embers", "50mm f/2.2", "Slow-push stabilization out of chaotic dust", "Counterattack drives raiders back; tunnel collapses", "0-5s explosive timber collapse seals rear half of Nether fissure burying attackers; 5-10s heavy stone dust slowly settles around battered defenders; 10-15s pinned beneath broken vault beam, C05 stirs faintly", "Smoke clears to reveal trapped envoy's cold ember glow", None, None, "Thunderous rockfall, coughs, metallic groan", "Orchestra cuts sharply to hollow ringing echo"),
    ("S19", 2, "loc_deep_excavation", ["C02", "C05"], ["CHR_C02_COMMANDER_MASTER", "CHR_C05_ENVOY_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Stark cold violet crack-light illuminating C05's fractured armor", "65mm f/2.0", "Tight stalking dolly wrapping around chained envoy", "C05 emerges alive among wreckage and is restrained", "0-6s Ironclads heave collapsed beam clear and bind C05 in thick iron shackles; 6-11s C05 lifts scarred head with asymmetric broken horn stub locking eyes calmly with C02; 11-15s push tight to cold glowing crest etched on C05's chestplate", "Match-cut insignia straight into aftermath rubble", "C05", "Kill me now if it buys you sleep. It won't hold.", "Heavy iron shackles clinking, faint resonant armor hum", "Single mournful low cello sustains"),
    ("S20", 2, "loc_deep_excavation", ["C04"], ["CHR_C04_OVERSEER_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Bleak low lantern glow over blood-slick ash and broken carts", "35mm f/2.8", "Slow melancholic crane drift across wreckage", "Brutal aftermath: dead, wounded, wrecked infrastructure", "0-6s silent Delvers pull tarp over fallen comrade beside snapped timber supports; 6-11s shattered gold cart sits tilted in soot; 11-15s C04 bends down, lifts intact glowing angular relic fragment from ash", "Follow C04 carrying recovered object toward archive", None, None, "Quiet dripping water, distant groan, ash underfoot", "Minimal bleak solo strings, zero percussion"),
    ("S21", 3, "loc_archive", ["C03", "C04"], ["CHR_C03_ARCHIVIST_MASTER", "CHR_C04_OVERSEER_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Tight overhead cool slate spotlight isolating artifact on table", "50mm f/2.0", "Overhead crane slowly rotating into tight macro", "C03 compares recovered object against ancient record", "0-6s C04 places soot-dusted fragment onto Archive slate table; 6-11s C03 slides ancient tablet beside it—every jagged edge and crown rune locks precisely into matching slot; 11-15s cold light flares across etched pattern filling frame", "Pattern fills frame transitioning smoothly to flashback", "C03", "Not broken armor. A seal key—stripped from the old gate.", "Heavy stone-on-slate clack, rising metallic ring", "Glassy ancient choir swells into flashback"),
    ("S22", 3, "loc_ancient_chamber", [], ["ENV_LIMESTONE_WALL_MOD_01"], "Monochromatic burnt-amber ash-storm flashback palette", "24mm f/4", "Sweeping panoramic glide over falling ancient city", "Flashback visualizing ancient infernal empire's fall", "0-6s vast ancient subterranean vaults burn beneath cascading ash; 6-11s tiny legionnaires fall before colossal shadows sweeping past giant arched gate; 11-15s blinding ember wave closes ancient iron portcullis matching present-day gatehouse", "Match-cut ancient closing gate to present prison gate", None, None, "Muffled cavernous roar, collapsing stone echo, wind howl", "Tragic cathedral brass motif plays slowly"),
    ("S23", 3, "loc_prison", ["C03", "C05"], ["CHR_C03_ARCHIVIST_MASTER", "CHR_C05_ENVOY_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Hard single-bar ceiling grate shaft cutting dark iron cell", "65mm f/2.0", "Locked medium two-shot alternating subtle push-in", "C05 delivers restrained cryptic warning in containment", "0-6s C05 sits utterly still beneath heavy dampener chains, violet cracks dim; 6-11s C05 speaks softly toward iron bars; 11-15s cut reaction onto C03's tightening grip on glyph-caliper staff", "C03 reacts sharply to exact phrase", "C05", "We didn't march to take your ore. We ran from the landlord.", "Distant chain clink, dripping cell floor, echoing whisper", "Low sub-bass pulse creeps beneath silence"),
    ("S24", 3, "loc_prison", ["C02", "C03"], ["CHR_C02_COMMANDER_MASTER", "CHR_C03_ARCHIVIST_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Split cold blue cell spill vs warm corridor torch behind C02", "40mm f/2.5", "Reverse angle push bridging conflict between C02 and C03", "C02 rejects prophecy; C03 forces physical proof", "0-5s C02 scoffs stepping beside bars; 5-10s C03 holds up interlocking stone seal fragments right under C02's lantern light; 10-15s C02's expression hardens—cut sharply onto sprawling map slate", "Hard cut to subterranean survey map table", "C02", "Fairy tales don't plug breaches.", "Heavy gauntleted fist striking stone rail", "Sharp string staccato punctuates argument"),
    ("S25", 3, "loc_guard_post", ["C02", "C03"], ["CHR_C02_COMMANDER_MASTER", "CHR_C03_ARCHIVIST_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Warm map lamps casting long shadows across carved stone relief", "35mm f/2.8", "Top-down slow push toward distant red marker", "Multiple breach markers accumulate across carved map", "0-6s carved stone relief map of subterranean holds laid under lamps; 6-11s scouts slide six new jagged obsidian fracture pins across neighboring territories; 11-15s camera dives swiftly toward blinking ember marker at rival hold", "Seamless match-push into distant burning citadel", "C03", "Six fractures in four watches. Every hold along the seam.", "Obsidian tokens clicking harshly onto stone", "Urgent repeating bass figure accelerates"),
    ("S26", 3, "loc_rival_citadel", [], ["ENV_LIMESTONE_WALL_MOD_01"], "Towering volcanic firestorm silhouette across pitch-black chasm", "24mm f/4", "High aerial dolly past collapsing vaulted bridge", "Distant rival stronghold burning and falling", "0-6s vast rival stone bastion silhouetted against choking smoke and bright magma jets; 6-11s massive archway collapses dropping screaming tiny silhouettes into abyssal chasm; 11-15s rushing orange fire blast fills lens", "Fire flare match-cuts straight into Forge furnace", None, None, "Roaring firestorm, cracking colossal masonry, distant cries", "Apocalyptic low brass + distant choir hits"),
    ("S27", 4, "loc_forge", ["C04"], ["CHR_C04_OVERSEER_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Blinding orange molten crucible lighting pitted black iron", "35mm f/2.8", "Rhythmic mechanical dolly across roaring workshop", "Forge & workshop ramp up war defenses", "0-5s blinding slag pours into spiked gatehouse molds; 5-10s trip-hammer slams white-hot iron spraying sparks across damp stone floor; 10-15s fresh iron bulkhead plate swung by overhead gantry chain toward breach corridor", "Track finished reinforcement plate moving right-to-left", None, None, "Bellows roar, deafening anvil clang, boiling quench hiss", "Heavy rhythmic industrial percussion drives cue"),
    ("S28", 4, "loc_feed_hall", ["C04"], ["CHR_C04_OVERSEER_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Dusty harsh amber lantern light amid crowded grim queue", "40mm f/2.8", "Tracking shoulder-height shot moving through crowd", "War cost visible in ration queue and fresh recruits", "0-6s exhausted bandage-wrapped workers queue silently for reduced fungal rations; 6-11s newly recruited armored Ironclads step past carrying crude spears; 11-15s single battered worker exits through arched hall toward deeper gloom", "Worker exits straight into dark archway of Archive", None, None, "Coughing crowd, tin ladle scraping empty cauldron, boots", "Somber pulsing strings underscore attrition"),
    ("S29", 4, "loc_archive", ["C03"], ["CHR_C03_ARCHIVIST_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Stark cold rim light slicing deep soot darkness", "50mm f/2.0", "Slow orbit behind C03 closing iron-bound ledger", "Research confirms returning sovereign—not ordinary raid", "0-6s C03 aligns brass caliper over ancient strata map matching deep-level heat spikes to exact concentric circle; 6-11s realizes center sits directly beneath their own Dungeon Heart; 11-15s C03 slams ledger shut and turns decisively to iron doors", "C03 strides toward door bridging to command approach", "C03", "It isn't an invasion. It's a foreclosure.", "Heavy brass book latch snap, swift echoing footsteps", "Music strips down to cold ticking percussion"),
    ("S30", 4, "loc_claim_corridor", ["C02", "C03"], ["CHR_C02_COMMANDER_MASTER", "CHR_C03_ARCHIVIST_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Long rhythmic pools of brazier light down grand vaulted hall", "35mm f/2.8", "Back-tracking steadicam leading both characters", "C02 and C03 walk together toward throne command", "0-6s tall gaunt C03 and armored broad C02 stride side-by-side through fortified ribbed corridors; 6-11s nervous workers flatten against walls watching silently; 11-15s massive double iron doors swing ponderously inward on lit throne dais", "Doors open wide framing C01 silhouette", None, None, "Synchronized armored and staff footsteps, groaning bronze hinges", "Foreboding drumbeat slowly rises in volume"),
    ("S31", 4, "loc_treasury_throne", ["C01", "C02", "C03"], ["CHR_C02_COMMANDER_MASTER", "CHR_C03_ARCHIVIST_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Monumental crimson hearth glow rimming C01 in center frame", "28mm f/4", "Low symmetrical wide framing all three silhouettes", "Warning delivered to C01; choices framed sparsely", "0-6s C02 and C03 halt cleanly at foot of dais before C01's looming back silhouette; 6-11s C03 lays glowing seal key down; 11-15s C01 does not flinch as deep booming subterranean rumble shakes suspended chains", "Cut sharply on deep resonant seismic rumble", "C03", "Hold the line, bend the knee, or take the chain yourself.", "Stone slam, massive resonant seismic bass boom", "All upper notes vanish into cavernous rumble"),
    ("S32", 4, "loc_deep_gate", [], ["CHR_C06_DEVIL_GATE_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Pitch obsidian blackness cracked by molten crimson-orange slit", "24mm f/4", "Slow ominous axial push-in toward giant spiked bars", "Ancient monolithic gate awakens far below the dungeon", "0-6s towering spiked wrought-iron portcullis gate suspended on colossal vertical chains appears out of falling ash; 6-11s hairline magma seams flare behind bars illuminating carved fictional glyphs; 11-15s slow push into blazing shadow behind bars", "Push slowly straight into fiery shadowed cavity", None, None, "Gigantic groaning iron chains, furnace roar echoing far away", "Abyssal sub-bass brass blast (distant warning)"),
    ("S33", 4, "loc_deep_gate", ["C06"], ["CHR_C06_DEVIL_GATE_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Colossal blistering crimson-orange backlight silhouetting vast form", "21mm f/4", "Ultra-low static awe frame dwarfed by portcullis", "First unmistakable silhouette fragment of C06", "0-6s blazing ash swirls upward behind monumental iron bars; 6-11s titanic shadowed chest and wide sweeping curved horns of C06 emerge half-obscured behind molten smoke, dwarfing 30-meter gatehouse; 11-15s glowing ember crest between horns flares once like furnace eye", "Match colossal silhouette horn curve to ancient statue", None, None, "Colossal low magma inhale, vibrating iron spikes", "Deep demonic choir unison sustains single dread chord"),
    ("S34", 5, "loc_gatehouse", ["C02"], ["CHR_C02_COMMANDER_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Warm disciplined torchlight lining rows of gleaming dark iron", "35mm f/2.8", "Crane rising over braced battle-ready ranks", "Present-day army prepares behind fortified choke works", "0-6s C02 stands overlooking double-tiered gatehouse and armed squads of Ironclads, Arbalests, and Stalkers; 6-11s traps armed, oil cauldrons lit, engineers tightening chain winches; 11-15s C02 shifts focus sharply down silent dark outer corridor", "Focus pull down outer corridor toward warning flare", "C02", "No ground given without blood paid.", "Hundreds of armor plates shifting in unison, winch ticks", "Relentless war ostinato builds tightly"),
    ("S35", 5, "loc_claim_corridor", [], ["ENV_LIMESTONE_WALL_MOD_01"], "Violent flickering amber warning lamp meeting cold rising haze", "32mm f/2.8", "Tense tracking retreat beside fleeing scout", "Nether pressure builds; stone bends; scouts fall back", "0-6s dust dances vertically off flagstones as subtle thermal shimmer warps dark masonry; 6-11s distant torch banks extinguish in sudden negative pressure wave; 11-15s scout runs past camera chasing bright red warning flare back to Archive", "Follow red warning flare straight into Archive doorway", None, None, "Extinguishing flame whoosh, whining wind through stone cracks", "Rising microtonal string cluster escalates tension"),
    ("S36", 5, "loc_archive", ["C03"], ["CHR_C03_ARCHIVIST_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Harsh low-angle candle/ember glow casting gaunt shadow upward", "50mm f/2.0", "Tight circling dolly revealing horrifying realization", "C03 realizes ancient glyph is a deed of ownership", "0-6s C03 overlays glowing breach pins over ancient deed tablet; 6-11s exact shape traces colossal collar and chain seal claiming every dungeon layer; 11-15s C03 backs away trembling slightly—cut abruptly on slamming command doors", "Hard cut on bursting iron doors", "C03", "We read it backward. It never warned us to flee. It marked us owned.", "Whispered brittle paper drop, thunderous door slam", "Choir fractures into piercing discordant chord"),
    ("S37", 5, "loc_prison", ["C05"], ["CHR_C05_ENVOY_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Pulsing cold violet cracks flickering wildly inside trembling cell", "85mm f/1.8", "Extreme close-up slowly pulling back to iron bars", "C05 delivers terrified final warning as iron shakes", "0-6s C05 presses trembling shoulder against vibrating pitted iron bars; 6-11s cold violet energy sputters erratically across fractured armor as C05 stares past camera in raw fear; 11-15s iron rivets groan and dust shakes violently loose from ceiling", "Trembling black iron cuts directly to throne scale", "C05", "Count your chains. Every one of them remembers his hand.", "Screaming stressed metal rivets, shuddering heavy chains", "Total musical silence except trembling iron drone"),
    ("S38", 5, "loc_deep_gate", ["C01", "C06"], ["CHR_C06_DEVIL_GATE_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Visual direction centerpiece: colossal crimson ember glow behind towering spiked iron gate", "24mm f/4", "Slow majestic push past lone silhouette of C01 toward gate", "C01 faces the scale of the impending awakening", "0-6s lone dark cloaked figure of C01 stands tiny on ash-covered flagstones before towering vertical chain-hung spiked portcullis; 6-11s molten red-orange mist billows upward outlining colossal horned upper torso of C06 looming directly behind bars; 11-15s camera begins inexorable slow vertical rise into swirling ember darkness", "Rise steadily upward into gathered blazing darkness", None, None, "Colossal roaring heat haze, taut massive iron chain groaning", "Full somber dark choir + brass reaches awe climax"),
    ("S39", 5, "loc_deep_gate", ["C03", "C06"], ["CHR_C06_DEVIL_GATE_MASTER", "CHR_C03_ARCHIVIST_MASTER", "ENV_LIMESTONE_WALL_MOD_01"], "Blazing ember core flaring bright behind iron bars then plunging into shadow", "28mm f/4", "Hold towering symmetrical silhouette then fade swiftly to black", "Definitive announcement: The Devil approaches.", "0-6s ash streaks past lens as monumental horned crown between massive chains pulses molten crimson; 6-11s low measured authoritative voice of C03 delivers final verdict over rising roar; 11-15s hard breath-hold silence then seamless fade to pure darkness", "Hold absolute black into original title card", "C03", "The Devil approaches.", "One colossal iron bar strike + booming sub-bass tail", "Single devastating brass/choir chord cuts cleanly to black"),
    ("S40", 5, "loc_title_transition", [], ["ENV_LIMESTONE_WALL_MOD_01"], "Stark obsidian black with restrained molten-iron title relief", "35mm f/4", "Static lock evolving seamlessly into starting cavern ambush", "Original title treatment resolving into gameplay ambience", "0-6s sculpted forged-iron title 'DEVIL APPROACHES' emerges briefly through dying crimson ember smoke with zero clutter; 6-11s embers drift down and fade gently; 11-15s sustained wind/chain rumble dissolves directly into starter Dungeon Heart gameplay ambience with zero world-canon jump", "Seamless transition to main menu / Act 1 starting cavern", None, None, "Dying hearth crackle, faint distant mining pick, deep cave wind", "Final resonant contrabass harmonic resolves to game ambient bed"),
]


def fmt_tc(sec: int) -> str:
    m, s = divmod(sec, 60)
    return f"{m:02d}:{s:02d}"


def fmt_srt_time(sec: int) -> str:
    m, s = divmod(sec, 60)
    return f"00:{m:02d}:{s:02d},000"


def main() -> None:
    assert len(SHOTS) == 40, f"Expected 40 shots, got {len(SHOTS)}"
    manifest_shots = []
    srt_lines = []
    srt_idx = 1

    screenplay_md = [
        "# Devil Approaches — 10-Minute Opening Cinematic Screenplay",
        "",
        "**Editorial Specification:** Exactly `600.0 s` (`14,400 frames` @ `24 fps`, UHD `3840x2160` 16:9 delivery master)  ",
        "**Segment Plan:** `40 × 15-second` coherent standalone segments (`S01–S40`)  ",
        "**Canonical Asset Lock:** Visual direction anchored to [`docs/production/references/visual_direction_gate_colossus.jpg`](../../docs/production/references/visual_direction_gate_colossus.jpg) (reference only).",
        "",
        "---",
        "",
    ]

    continuity_md = [
        "# Devil Approaches — 40-Shot Continuity & State Ledger",
        "",
        "| Shot | In–Out | Location | Cast | Lighting Key | Transition Out | Carryover State |",
        "|---|---|---|---|---|---|---|",
    ]

    audio_md = [
        "# Devil Approaches — 600s Audio & Music Cue Sheet",
        "",
        "**Delivery Master:** `48 kHz / 24-bit WAV` lossless stems (`Dialogue`, `Music`, `SFX`, `Ambience`), stereo/multichannel bed + mono positional FX where applicable. Zero imitated scores or celebrity vocal likenesses.",
        "",
        "| Shot | In–Out | Music Arc / Motif | Key SFX | Dialogue |",
        "|---|---|---|---|---|",
    ]

    for idx, row in enumerate(SHOTS):
        (sid, act, loc, cast, assets, lighting, lens, movement, beat, action,
         handoff, speaker, line, sfx, music_cue) = row

        start_s = idx * SHOT_SEC
        end_s = start_s + SHOT_SEC
        start_f = idx * FRAMES_PER_SHOT
        end_f = start_f + FRAMES_PER_SHOT

        cast_text = " ".join(CAST_DESC[c] for c in cast) if cast else "No foreground principal characters."
        positive_prompt = (
            f"{WORLD_STYLE} Location: {loc}. Lighting: {lighting}. Camera: {lens}, {movement}. "
            f"Subjects: {cast_text} Action beats: {action}. "
            f"Physical contact, scale, material wear, soot, lighting direction, and camera axis remain physically consistent throughout all 15 seconds."
        )

        prev_shot = SHOTS[idx - 1][0] if idx > 0 else None
        next_shot = SHOTS[idx + 1][0] if idx < 39 else None
        dialogue_entries = []
        if speaker and line:
            dialogue_entries.append({
                "dialogue_id": f"DLG_{sid}_01",
                "speaker": speaker,
                "start_offset_sec": 3.0,
                "end_offset_sec": 11.0,
                "text": line,
                "voice_ref_id": f"VOICE_{speaker}_ORIGINAL",
                "emotion": "restrained_grim" if speaker in ("C03", "C05") else "gravelly_practical",
            })
            srt_lines.append(f"{srt_idx}\n{fmt_srt_time(start_s + 3)} --> {fmt_srt_time(start_s + 11)}\n[{speaker}] {line}\n")
            srt_idx += 1

        manifest_shots.append({
            "shot_id": sid,
            "editorial_start_frame": start_f,
            "editorial_end_frame_exclusive": end_f,
            "duration_sec": SHOT_SEC,
            "timecode_in": fmt_tc(start_s),
            "timecode_out": fmt_tc(end_s),
            "act": act,
            "story_beat": beat,
            "location_id": loc,
            "lighting": lighting,
            "cast_ids": cast,
            "approved_asset_ids": assets,
            "camera": {
                "lens": lens,
                "movement": movement,
                "aspect_ratio": "16:9",
                "fps": FPS,
                "target_resolution": "3840x2160",
                "color_profile": "ACEScg_working_Rec709_delivery_preview",
            },
            "provider_target": "alfred_video_gen_or_ue5_sequencer",
            "seed": 20261226 + idx,
            "positive_prompt": positive_prompt,
            "negative_constraints": NEG_CONSTRAINTS,
            "first_keyframe_hash": None,
            "final_keyframe_hash": None,
            "preceding_shot": prev_shot,
            "succeeding_shot": next_shot,
            "transition_type": "match_cut" if "match" in handoff.lower() else ("fade_black" if sid == "S39" else "continuous_or_motivated_cut"),
            "handoff_note": handoff,
            "audio_cues": {"sfx": sfx, "music": music_cue},
            "dialogue_lines": dialogue_entries,
            "acceptance_tests": [
                "exact_360_editorial_frames_24fps",
                "canonical_anatomy_armor_silhouette_match",
                "no_flicker_teleport_or_malformed_text",
                "color_and_lighting_direction_continuity",
            ],
            "status": "blocked_awaiting_alfred_and_ue5",
        })

        screenplay_md.extend([
            f"### {sid} — `{fmt_tc(start_s)}–{fmt_tc(end_s)}` (Act {act} | `{loc}`)",
            f"**Beat:** {beat}  ",
            f"**Camera:** {lens} — {movement} | **Lighting:** {lighting}  ",
            f"**Action:** {action}",
        ])
        if speaker and line:
            screenplay_md.append(f"\n> **{speaker}:** \"{line}\"")
        screenplay_md.extend([
            f"\n*Audio:* {sfx} | *Score:* {music_cue}  ",
            f"*Handoff → {next_shot or 'GAMEPLAY'}:* {handoff}",
            "",
        ])

        continuity_md.append(
            f"| {sid} | {fmt_tc(start_s)}–{fmt_tc(end_s)} | `{loc}` | {', '.join(cast) or '—'} | {lighting[:42]}… | {handoff[:38]}… | Pending keyframe lock |"
        )
        audio_md.append(
            f"| {sid} | {fmt_tc(start_s)}–{fmt_tc(end_s)} | {music_cue} | {sfx} | {f'{speaker}: \"{line}\"' if speaker else '—'} |"
        )

    manifest = {
        "schema_version": "1.0.0",
        "film_title": "Devil Approaches — Opening Cinematic",
        "editorial_fps": FPS,
        "total_shots": 40,
        "editorial_duration_sec": 600,
        "total_editorial_frames": 14400,
        "delivery_spec": {
            "resolution": "3840x2160",
            "aspect_ratio": "16:9",
            "fps": 24,
            "burned_in_captions": False,
            "master_format": "EXR_or_PNG_sequence_plus_lossless_mezzanine",
            "audio_format": "WAV_48kHz_24bit_separate_stems",
            "note": "Record native generation resolution/FPS separately if upscaled/interpolated; never claim upscaled media as native 4K.",
        },
        "shots": manifest_shots,
    }

    (OUT / "shot_manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    (OUT / "intro_en.srt").write_text("\n".join(srt_lines) + "\n", encoding="utf-8")
    (OUT / "SCREENPLAY.md").write_text("\n".join(screenplay_md) + "\n", encoding="utf-8")
    (OUT / "CONTINUITY_LEDGER.md").write_text("\n".join(continuity_md) + "\n", encoding="utf-8")
    (OUT / "AUDIO_CUE_SHEET.md").write_text("\n".join(audio_md) + "\n", encoding="utf-8")
    print(f"Generated 40-shot cinematic package (600s / 14,400 frames) in {OUT.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
