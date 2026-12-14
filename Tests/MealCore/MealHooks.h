// Declarations in the generated C translation unit. The active binding
// exists only during a single call. An ordinary engine call has no sidecar.
static MealState *mealState;
static void meal_arrive(int index);
static void meal_reject(int type);
static void meal_depart(int index,int kind,int actor);
static void meal_admit(int index,int parent);
static void meal_remove(int index,int last);
static void meal_charge(int index,float movement);
static void meal_view(int index,float vision);
static void meal_visible(int index,float distance2);
static void meal_decision(int index,int nearest,int remains,float attenuation);
static void meal_before(int actor,int light);
static void meal_base(float gross,float base);
static float meal_offer(int actor,int light,float ordinary);
static void meal_paid(int actor,int light,float value);
static void meal_push(int index);
