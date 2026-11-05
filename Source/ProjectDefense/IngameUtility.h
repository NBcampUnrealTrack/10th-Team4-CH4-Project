class FIngameUtility
{
public:
	static constexpr float MIN_DAMAGE_AMOUNT = 1.0f;
	static float CalculateCommonRealDamage(float Damage, float Defense);
};

inline float FIngameUtility::CalculateCommonRealDamage(float Damage, float Defense)
{
	float RealDamage = FMath::Max(Damage - Defense, MIN_DAMAGE_AMOUNT);
	return RealDamage;
}
