# Solitary light catalogue fixtures

Run `./Tests/FoodCatalogue/Run.ps1` from the project root with PowerShell, the MSVC x64 tools and the Windows SDK. Each run prints its own directory under `Saved/FoodCatalogue`. The runner compiles an unchanged reference core and adds observations to a temporary second copy. The game does not include the [catalogue](../../LumenCore/Core/food_catalogue.h).

## Evidence

- `Historical.csv` covers Sea 71001 through tick 1,920 for rules 1, 2, 3, 4, 100 and 101. Every tick compares the entire native context with the reference. For 3, 100 and 101 the runner also checks every output column against [archived field rows](../../Notes/Data/10.1/Field/Field.csv). Paid singles equal `singles - zeroMeals`.
- `Budget.csv` contains one aggregate row (source 0) and one row per source. Each successful solitary allocation supplies one light split between `incomingA` and `incomingB`. Rejections have no source. Arrivals equal stock plus expiry, blight and consumption. Pearls are counted separately. Energy columns cover consumed singles only. Gross is the value at contact, base includes habitat and ceiling is the upper bound after habitat. Offered equals absorbed plus saturation. Unconverted equals ceiling minus offered. Habitat debit measures fertility removed, in its own units.
- `Receipt.bin` is a local C layout fixture for the C++ reader. It contains one canonical catalogue, a cue and a meal. The reader checks the original catalogue after opening a sea without the third source. It rejects stale or inconsistent records. This file has no game save support.

Rule 100 also runs with observations disabled, one source, hidden identical nutrition, two complementary compositions, a neutral inherited marker and reversed compositions. The marker steps by one at each bud and reflects at ±8. All arms use native nutrition and automatic contact. No composition reaches the controller or changes gain. The fixtures test bookkeeping and identity only.

## Identity

Open the catalogue once with `ll_food_open`. Keep the validated copy with its world. After successful solitary placement and generation increment, `ll_food_assign` uses the creation era, one-based native slot, birth tick, generation and origin coordinates. Only the eight-byte tag accompanies the slot in the proposed layout. Older rules without generation counters use a test-only counter. The observer retains exact origin coordinates separately.

Resolve against the original catalogue and the current slot key with `ll_food_resolve`. A move, a change of era or a new mixture leaves the original receipt intact. Match the observer run as well as the historical key before showing a record. Capture the native nearest single before movement, including replacement by remains. Record the contact location, actor, actual return from `gain` and habitat debit before discarding the slot. A recorded zero differs from a missing record.

The cases after the neutral comparisons use constructed copies, including a full pool, a same-tick reuse, a replacement founder and a swept light. The native sweep rejects a nutrition-band crossing. A second stroke crosses a fertility footprint boundary on flat relief. The later tide changes the feeding value.
