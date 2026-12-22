// US-T1242: the relic chains' text (see RelicChains.h). Canon: docs/HISTORY.md, "The relics".

#include "Lore/RelicChains.h"

namespace SpaceGod::Core
{
	const cs::List<RelicChain>& RelicChain::All()
	{
		static const cs::List<RelicChain> all = {
			{ "The Long Road", RelicPart::Drive, "relic drive", "The hull crosses between the stars on its own, at four light-years a day and fifteen a jump.",
				{ "The plates are cut with rows of short lines, each a little longer than the last. Laid against a chart they are distances: "
				  "from this star to the next, and from that one to the one after. It is a route.",
				  "The second ring carries the same rows, continued. Beside each distance is a time, and the times are short. Whatever kept this "
				  "road went from ring to ring in days, and did it often enough to wear grooves in the docking collars.",
				  "The last ring was a workshop. The part that drove them hangs in its cradle, finished and never collected. There is no sign of "
				  "a struggle and no sign of a hurry. The road was simply not used again." } },
			{ "The Listening Rings", RelicPart::Sensor, "relic ear", "The hull's sensors reach half as far again.",
				{ "This ring faces outward. Its whole outer band is one surface, smooth to the width of an atom, and every support behind it is "
				  "there to keep it still. It is an ear.",
				  "A second ear, turned to another part of the sky. Its archive is a long record of one thing: silence, measured carefully, for "
				  "eleven thousand years.",
				  "The third record ends on an ordinary day. For eleven thousand years it says nothing, and then it holds one entry, and the "
				  "ring was shut down from the inside. The entry is a direction. It points along the plane of the galaxy, and it has nothing "
				  "in it that any survey has found." } },
			{ "The Closed Gate", RelicPart::Weapon, "relic lance coil", "The hull's own weapons hit a quarter harder.",
				{ "The spans of this ring did not fall. They were cut, from the inner side, by something that had a clear view of all of them. "
				  "The cuts are clean and evenly spaced.",
				  "The same cuts, on a ring forty times the age of the first town on Earth. The heat marks run inward. Whoever did this stood "
				  "in the middle of their own work and turned the beam on it.",
				  "Here the beam itself was left behind, its coil still wound. A line of marks beside it repeats what the other two rings say, "
				  "and the survey services' linguists will only sign one reading of it: that the way was closed on purpose, and that it was "
				  "closed from this side." } },
		};
		return all;
	}
}
