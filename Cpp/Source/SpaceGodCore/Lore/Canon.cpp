// US-T1244: the canon tables (see Canon.h). Every date here is docs/HISTORY.md's.

#include "Lore/Canon.h"

#include "Lore/LoreKeys.h"
#include "Ships.h"

namespace SpaceGod::Core
{
	const cs::List<CanonPower>& Canon::Powers()
	{
		static const cs::List<CanonPower> powers = {
			{ "Sol Federation", 2452, "Earth Orbital",
				"Founded 2452, when the Sol Authority on Earth, the Moon and Mars reorganised after the First Charter War; its roots are the Orbital Accords of 2146." },
			{ "Belt Consortium", 2431, "Ceres Hub",
				"Founded 2431, declared at Ceres Hub by the Belt's settlements and companies after the Ceres Strike, and recognised by Earth in the Treaty of Vesta." },
			{ "Outer Reach Compact", 2489, "Kraken Port",
				"Founded 2489, when Titan, Callisto and the outer moons signed its charter at Kraken Port; it has fought the Federation three times since." },
			{ "Independent", 2520, "",
				"Founded in the 2520s by crews who took no side in the Charter Wars, flew their own colours and were left alone because everyone needed their cargo." },
			{ "Black Banner", 2840, "",
				"Founded in the 2840s as a confederation of raiders working the long gate lanes, grown into a nation of outlaws with havens in every system." },

			{ "Kepler Freight Lines", 2238, "Earth Orbital",
				"Chartered at Earth Orbital in 2238 to run cargo between Earth, the Moon and the Lagrange stations. It is the oldest company still trading." },
			{ "Vesta Ore and Haulage", 2319, "Ceres Hub",
				"Founded at Ceres in 2319, in the first years of the Belt rush." },
			{ "Jovian Bulk Carriers", 2368, "Ganymede Union",
				"Founded on Ganymede in 2368 to carry the ice and helium-3 of Jupiter's moons." },
			{ "Kraken Hydrocarbon Company", 2401, "Kraken Port",
				"Founded at Kraken Port in 2401 to pump Titan's seas, which are worth more than any ore." },
			{ "Meridian Free Traders", 2526, "Tycho City",
				"Founded at Tycho City in 2526 by crews who would carry for either side of the Second Charter War. It is the oldest of the Independents' companies." },
			{ "Long Haul Carrying Company", 2611, "Ares Prime",
				"Founded at Ares Prime in 2611, and now the largest of the Independents' companies." },
			{ "Ares Haulage", 2622, "Ares Prime",
				"Founded in 2622, eight years after the cruise drive, and made rich by carrying a solar system that had become one economy." },

			{ "Centauri Accord", 2716, "New Kentaurus",
				"Founded 2716 at New Kentaurus, on Proxima b, seven years after the first gate opened. Lantern's descendants had governed themselves for three generations by then; they signed the Accord so that Sol would have to deal with three stars as one state." },
			{ "Toliman Combine", 2733, "Toliman Forge",
				"Founded 2733 by the yard owners of Toliman Forge. The Accord needed gates and hulls and could pay only in leases, so the Combine holds Alpha Centauri A and B's stations under a lease that runs until 3033." },
			{ "Kentaurus Free Traders", 2721, "New Kentaurus",
				"Founded 2721 by the crews who had worked the slow run between the three stars before the gate, and would not sign on with the companies that came through it." },
			{ "Long Dark", 2795, "Blackhollow",
				"Founded about 2795, when a survey crew at Blackhollow was left unpaid and unrelieved for two years. They stopped waiting. It is older than the Black Banner and has never joined it." },
			{ "Kentaurus Carrying Company", 2748, "New Kentaurus",
				"Founded at New Kentaurus in 2748 by free traders who wanted a timetable." },
			{ "Toliman Bulk", 2740, "Toliman Forge",
				"Founded in 2740 as the Toliman Combine's own ore fleet." },
			{ "Proxima Line", 2712, "New Kentaurus",
				"Founded at New Kentaurus in 2712, the first company beyond Sol. Its first ship was the tug that met the first freighter through the gate." },

			{ "Arrowhead Metals", 2824, "Ironside",
				"Founded 2824 under the Frontier Charter, which gave it the hot mining worlds of Barnard's Star for a century. The Federation bought the charter out in 2924 and kept the company." },
			{ "Runaway Star Traders", 2730, "Arrow Station",
				"Founded about 2730 by the small crews who supplied Arrow Station before the Federation made Barnard's Star a province." },
			{ "The Drift", 2851, "Slipstream",
				"Founded 2851 by the crew of a freighter impounded at Arrow Station, who stole her back and live in her hull still. It pays the Black Banner a share and takes no orders." },
			{ "Twin Dark Authority", 2771, "Cloudbreak",
				"Founded 2771 by the skimmer crews of Cloudbreak. Nobody else wanted two brown dwarfs with no worlds, so nobody objected." },
			{ "Cloudline Extraction", 2826, "Ironrain",
				"Founded 2826 to dredge the iron clouds of Luhman 16B under a Frontier Charter that nobody has asked to have back." },
			{ "Ember Lantern Traders", 2790, "Cloudbreak",
				"Founded 2790. They hung a lamp at the gate for ships coming in to a system with almost no light, and kept the name." },
			{ "Wolf Flare Accord", 2784, "Flarewall",
				"Founded 2784, the year after a flare killed four hundred people at Wolf 359 whose shelters belonged to four different owners. The Accord began as one agreement about shelters." },
			{ "Leo Mining Combine", 2829, "Cinderfall",
				"Founded 2829 from the claims at Cinderfall, which were too poor to work apart." },
			{ "Flarewatch Free Traders", 2788, "Flarewall",
				"Founded 2788 by the pilots who flew the flare watch and sold the warnings. The warnings are free now; the cargo is not." },
			{ "Ursa Commonwealth", 2922, "Ursa Station",
				"Founded 2922, when the Frontier Charter over Lalande 21185 ran out and the settlers voted not to have another." },
			{ "Hearthstone Combine", 2822, "Hearthstone",
				"Founded 2822, the first company to win a Frontier Charter. It ruled Lalande 21185 for a hundred years and has been one voice among several since." },
			{ "Great Bear Carriers", 2850, "Ursa Station",
				"Founded 2850 by haulers who carried what the Hearthstone Combine would not." },
			{ "Sirian Directorate", 2760, "Canicula",
				"Founded 2760 to share out the sunlight of Sirius A. Every station there lives on the same star at the same distance, and the Directorate decides who may stand in whose light." },
			{ "Canis Major Foundries", 2831, "Pup Forge",
				"Founded 2831 to smelt rubble in the light of the white dwarf, which costs nothing and never goes out." },
			{ "Dogstar Free Traders", 2775, "Canicula",
				"Founded 2775 by supply crews. Sirius has no worlds and grows nothing, so everything eaten there has come through a gate." },
			{ "Eridani Union", 2744, "Eridanus",
				"Founded 2744. The sleeper ship Wayfarer's Rest reached Epsilon Eridani in 2697 and her people had the belts to themselves for forty years before the gate; the Union is their council, grown up." },
			{ "Aegir Deepworks", 2835, "Ran",
				"Founded 2835 to skim AEgir and mine the inner belt. Ships and planet spell the name differently and neither will give way." },
			{ "River Traders", 2749, "Eridanus",
				"Founded 2749 by the first pilots to run the Eridani lanes from the gate to both belts." },
			{ "Wave Daughters", 2876, "Wavecrest",
				"Founded 2876 by crews of both fleets who were stranded at Epsilon Eridani when the Gate War ended and nobody sent for them. They are named for the nine daughters of Aegir." },
			{ "Ross Landing Council", 2756, "Calm Harbour",
				"Founded 2756 at the landing field on Ross 128 b, where the first settlers met every tenth day to share out dome space. The meeting is still held every tenth day." },
			{ "Virgo Quarrying", 2840, "Ross Quarry",
				"Founded 2840 to feed the builders of Calm Harbour." },
			{ "Quiet Star Freight", 2770, "Calm Harbour",
				"Founded 2770, and named for a star that rarely flares." },
			{ "Indus Protectorate", 2912, "Indus Station",
				"Founded 2912, when Epsilon Indi's three settlements asked the Federation and the Compact to leave, and built enough guns that both agreed." },
			{ "Indus Gas and Ore", 2838, "Tucana Quarry",
				"Founded 2838 to skim the super-Jupiter and work the rubble round it." },
			{ "Peacock Free Traders", 2860, "Indus Station",
				"Founded 2860. Their ships are painted, all of them, all over." },
			{ "Ceti Federation", 2766, "Cetus Station",
				"Founded 2766. The sleeper ship Whale Song reached Tau Ceti in 2708, a year before the first gate opened, and her people took the news that home was now two days away with mixed feelings. They modelled their state on the one in Sol, corrected." },
			{ "Whale Road Mining", 2827, "Kiln",
				"Founded 2827 to mine the hot worlds of Tau Ceti." },
			{ "Cetus Free Traders", 2780, "Cetus Station",
				"Founded 2780 by crews who learned to fly in Tau Ceti's comets." },
			{ "Horologe Council", 2868, "Tidewater",
				"Founded 2868 by three mining worlds whose years are three, seven and thirteen days long. Its first act was to agree a calendar." },
			{ "Clockwork Metals", 2845, "Balance Wheel",
				"Founded 2845 at Balance Wheel, on the middle world of GJ 1061." },
			{ "Escapement Carriers", 2872, "Tidewater",
				"Founded 2872 to run the short hops between the three worlds of GJ 1061, some of the fastest regular runs in human space." },
			{ "Sonar Assembly", 2797, "Sonar Landing",
				"Founded 2797 at Sonar Landing, on the world that radio telescopes on Earth sent a message to in 2017. The settlers were the first to receive it, and the Assembly opens each session by reading out a reply." },
			{ "Canis Minor Mining", 2843, "Echo Mines",
				"Founded 2843 to mine the hot inner world of Luyten's Star." },
			{ "Signal Free Traders", 2801, "Sonar Landing",
				"Founded 2801. They carry mail for nothing, on principle, and charge for everything else." },
			{ "Aries Settlement Board", 2806, "Golden Fleece",
				"Founded 2806 to bring settlers to Teegarden's Star, the last system reached in the Gate Century. It was meant to close when the domes were full." },
			{ "Ramshorn Mining", 2848, "Ramshorn",
				"Founded 2848 to mine the middle world of Teegarden's Star for the builders of Golden Fleece." },
			{ "Fleece Carriers", 2855, "Golden Fleece",
				"Founded 2855 to work the longest settled lane out from Sol. Their crews are paid by the light-year." },
		};
		return powers;
	}

	const CanonPower* Canon::Power(const cs::String& factionName)
	{
		for (const auto& p : Powers())
			if (factionName == p.Name) return &p;
		return nullptr;
	}

	cs::String CanonArticle::Key() const { return LoreKeys::Slug(cs::Cat("history-", Title)); }

	const cs::List<const char*>& Canon::Eras()
	{
		static const cs::List<const char*> eras = { "The Long Recovery", "The Cislunar Age", "The Expansion", "The Charter Wars", "The Lightless Crossing",
			"The Gate Century", "The Long Frontier", "The Threshold" };
		return eras;
	}

	const cs::List<CanonArticle>& Canon::Articles()
	{
		static const cs::List<CanonArticle> articles = {
			{ CanonKind::Person, 0, "Amara Vell", "First child of the Moon, 2124-2219",
				"Born at Shackleton Station on 9 March 2124, the first person born off Earth. She never visited it. Asked at ninety what she had missed, she said weather, and that she had been told it was overrated. The Moon keeps her birthday.",
				{ "body|Sol System|Moon" } },
			{ CanonKind::Person, 0, "Tobias Lindqvist", "Drafter of the Orbital Accords, 2098-2171",
				"A shipping lawyer who wrote the Orbital Accords of 2146 in eleven weeks because nobody senior thought a registry for orbit would matter. Every traffic call in human space still follows the order he put the words in: who you are, where you are, what you want.",
				{ "body|Sol System|Earth" } },
			{ CanonKind::Person, 1, "Ines Calderon Vega", "Chief engineer of the Thread, 2131-2189",
				"She ran the building of the Ascension Tether from its first anchor in 2163 through all three failures. She died two years before the first climber reached geostationary orbit in 2191. It carried her ashes, and the Tether Authority still leaves the first seat of the first climber each morning empty.",
				{ "body|Sol System|Earth" } },
			{ CanonKind::Person, 1, "Dmitri Solheim", "Pilot of the first fusion torch, 2215-2251",
				"He flew the first practical fusion drive in 2251 from Earth orbit to the Moon and back in a morning, and was killed four months later flying the second. The turn-over at the middle of a torch flight is still called a Solheim.",
				{ "body|Sol System|Moon" } },
			{ CanonKind::Person, 2, "Nkechi Adair", "Founder of Ceres Hub, 2259-2347",
				"A water prospector who staked Ceres in 2296 and, instead of selling the claim, sold berths on it. By the Belt rush of the 2310s every ship going outward stopped at her dock. She charged by the hour and never raised the price of water.",
				{ "body|Sol System|Ceres" } },
			{ CanonKind::Person, 2, "Marit Halloran", "First harbourmaster of Kraken Port, 2351-2430",
				"She landed on Titan's Kraken Mare in 2394 with ninety people and a pump. The port's oldest rule is hers: nobody is turned away from a warm room, whatever flag they came under. The Compact wrote it into its charter in 2489.",
				{ "body|Sol System|Titan" } },
			{ CanonKind::Person, 3, "Ruth Vantongeren", "Speaker of the Ceres Strike, 2380-2454",
				"An ore clerk who read the Belt's demands aloud on an open channel in 2423, and kept reading them every hour while the Sol Authority's ships closed in. She signed the Belt Consortium's charter in 2431 and the Treaty of Vesta in 2449, with the same pen.",
				{ "body|Sol System|Ceres" } },
			{ CanonKind::Person, 3, "Osei Marchand", "Admiral of the Compact, 2466-2531",
				"He commanded the Compact's fleet near Saturn in the first true fleet actions in history. After Callisto's largest town was destroyed in 2518 he offered his resignation to its survivors, who refused it. He died in the last month of the war.",
				{ "body|Sol System|Callisto", "body|Sol System|Saturn" } },
			{ CanonKind::Person, 4, "Yusuf Arkwright", "Captain of Lantern, 2521-2611",
				"He took Lantern out of Sol in 2566 and was woken one month in every ten to look after her. He was awake when she reached Alpha Centauri in 2611, and died before the first landing. He had spent just over four years awake on a voyage of forty-five.",
				{ "star|Alpha Centauri|Alpha Centauri" } },
			{ CanonKind::Person, 4, "Marguerite Tsai", "Inventor of the cruise drive, 2570-2662",
				"Her field drive of 2614 put Mars a day from Earth. She gave the patent to nobody and the drawings to everybody, and lived to see three companies sue each other over who had stolen it.",
				{ "body|Sol System|Mars" } },
			{ CanonKind::Person, 5, "Priya Lund", "Opener of the first gate, 2658-2740",
				"She threw the switch at Earth's L1 point in 2709, forty years after her mother had helped launch the sister gate toward Proxima. She went through on the first ship. The recording of her at the far side is eleven seconds of silence and then a request for a cup of tea.",
				{ "star|Alpha Centauri|Alpha Centauri" } },
			{ CanonKind::Person, 5, "Joao Ferreira Holt", "Captain of the Kittiwake, 2690-2768",
				"In 2734 he sent a boat to look at a warm mass drifting near Barnard's Star, and watched it eaten. He turned his ship round and ran for the gate with the pictures. He gave the Biomass no name; he always called it that thing.",
				{ "star|Barnard's Star|Barnard's Star" } },
			{ CanonKind::Person, 5, "Cora Whitlock", "Builder of the burn line, 2709-2791",
				"A flood engineer who was told in 2751 to wall in the Carolina Fall. She drew the line forty kilometres further back than she was asked to, and moved four million people behind it in nineteen days. It has never had to be moved again.",
				{ "body|Sol System|Earth" } },
			{ CanonKind::Person, 6, "Anselm Rourke", "The first Banner, about 2805-2871",
				"A lane pilot who lost his ship to a carrying company's lien, stole her back in 2843 and hung a black sheet across her name. Eleven crews joined him in a year. The Black Banner has had many leaders since and no portrait of the first.",
				{ "body|Sol System|Deimos" } },
			{ CanonKind::Person, 6, "Sunniva Dray", "Keeper of the Eridani gate, 2828-2902",
				"In 2872, with two forts and nine ships, she held the gate at Epsilon Eridani for sixteen days against a fleet. Every gate fort built since is laid out the way hers were. She would not say which side's fleet it had been; she said the gate did not ask.",
				{ "star|Epsilon Eridani|Epsilon Eridani" } },
			{ CanonKind::Person, 7, "Teodor Imai", "The man who counted, 2921-3004",
				"The Federation statistician who announced in 2968 that humanity's power use had passed 10^16 watts. He spent the rest of his life explaining that it was a measure of heat, not of merit.",
				{ "body|Sol System|Mercury", "body|Sol System|Earth" } },
			{ CanonKind::Person, 7, "Halvard Nystrom", "Speaker of the Compact, born 2951",
				"He refused to renew the Frontier Charter for Federation companies in 3009. He has said since that he expected a lawsuit. He is still Speaker, and the war that followed is in its seventh year.",
				{ "body|Sol System|Titan" } },

			{ CanonKind::Ship, 4, "Lantern", "Sleeper ship, launched 2566",
				"The first ship to leave for another star. She carried 2,000 people to Alpha Centauri at a tenth of the speed of light and arrived in 2611. Her hull was lived in for thirty years more, then stripped for the first domes at Proxima. What is left was towed to Lantern's Rest in 2742 and is looked after by nobody in particular, very carefully.",
				{ "graveyard|Alpha Centauri|Lantern's Rest" } },
			{ CanonKind::Ship, 5, "Threadbearer", "Gate tender, launched 2668",
				"The sleeper ship that carried the first gate's sister to Proxima, a voyage of forty years with a crew of sixty. When the gate opened in 2709 her crew met people who had left Sol that morning. She lies beside Lantern.",
				{ "graveyard|Alpha Centauri|Lantern's Rest" } },
			{ CanonKind::Ship, 4, "Wayfarer's Rest and Whale Song", "Sleeper ships, launched 2592 and 2589",
				"Two of the eleven ships that followed Lantern. Wayfarer's Rest reached Epsilon Eridani in 2697 and Whale Song reached Tau Ceti in 2708. Both were broken up for their metal, and both systems are governed by their passengers' descendants.",
				{ "star|Epsilon Eridani|Epsilon Eridani", "star|Tau Ceti|Tau Ceti" } },
			{ CanonKind::Ship, 4, "The three that never called", "Sleeper ships Evensong, Halcyon and Patience",
				"Three of the twelve sleeper ships of the Lightless Crossing were never heard from again: Evensong, Halcyon and Patience. Their arrival dates are still read out each year at Earth Orbital, and a channel is still kept clear for them.",
				{ "body|Sol System|Earth" } },
			{ CanonKind::Ship, 5, "Kittiwake", "Survey ship, in service 2719-2734",
				"The first ship to meet the Biomass, at Barnard's Star in 2734. She lost a boat and brought back the pictures. She was quarantined at once, never cleared, and was left where she was parked: the paperwork is still open.",
				{ "graveyard|Barnard's Star|Kittiwake's Berth" } },
			{ CanonKind::Ship, 6, "Iron Testament", "Battleship, lost 2872",
				"The largest ship lost in the Gate War, broken by two forts at the Epsilon Eridani gate in 2872 with the escorts Sabine and Good Measure. Navies stopped building single great ships within a generation, and this one is the reason they give.",
				{ "graveyard|Epsilon Eridani|Testament Field" } },
			{ CanonKind::Ship, 6, "Thousand Sparrows", "Carrier, in service 2904-2961",
				"The first of the great carriers, and the ship that proved a hundred fighters through a gate were worth more than one battleship. She was sold for scrap to Tau Ceti in 2961, where the breakers looked at her for a week and then refused the job.",
				{ "graveyard|Tau Ceti|Sparrows' Roost" } },
		};
		return articles;
	}

	const cs::List<CanonField>& Canon::Fields()
	{
		static const cs::List<CanonField> fields = {
			{ "Alpha Centauri", "Lantern's Rest", "Two old hulls hang here with their running lights still lit: Lantern, the first ship to cross to another star, and Threadbearer, who carried the first gate.",
				14, 0.35, 0.2, 0.9, { { "Lantern", ShipClass::Freighter }, { "Threadbearer", ShipClass::Freighter } } },
			{ "Barnard's Star", "Kittiwake's Berth", "A small survey ship lies here inside a ring of dead quarantine buoys: the Kittiwake, who met the Biomass first.",
				3.2, -0.7, 0.7, 0.1, { { "Kittiwake", ShipClass::Explorer } } },
			{ "Epsilon Eridani", "Testament Field", "Warships of the Gate War lie here where two forts broke them in 2872, the battleship Iron Testament among them.",
				7.5, 0.8, 0.55, -0.12, { { "Iron Testament", ShipClass::Battleship }, { "Sabine", ShipClass::Destroyer }, { "Good Measure", ShipClass::Destroyer } } },
			{ "Tau Ceti", "Sparrows' Roost", "A carrier hangs here with her decks open and empty: Thousand Sparrows, the first of the great carriers, sold for scrap and never cut.",
				4.4, -0.5, -0.85, 0.08, { { "Thousand Sparrows", ShipClass::Carrier } } },
		};
		return fields;
	}
}
