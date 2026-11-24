#pragma once
#include "CoreMinimal.h"

FORCEINLINE FQuat operator*(const float Scale, const FQuat& Q)
{
	return Q.operator*(Scale);
}

FORCEINLINE FQuat operator*(const double Scale, const FQuat& Q)
{
	return Q.operator*(Scale);
}

FORCEINLINE FQuat FQuat::MakeFromRotator(const FRotator& R)
{ return FQuat(R); }

FORCEINLINE FQuat FQuat::FindBetween(const FVector& Vector1, const FVector& Vector2)
{
		return FindBetweenVectors(Vector1, Vector2);
	}

inline const FQuat FQuat::Identity = FQuat(0.f, 0.f, 0.f, 1.f);

inline FQuat::FQuat(const FMatrix& M)
{

	if (M.GetScaledAxis(EAxis::X).IsNearlyZero() || M.GetScaledAxis(EAxis::Y).IsNearlyZero() || M.GetScaledAxis(EAxis::Z).IsNearlyZero())
	{
		*this = FQuat::Identity;
		return;
	}

	float s;

	const float tr = M.M[0][0] + M.M[1][1] + M.M[2][2];

	if (tr > 0.0f)
	{
		float InvS = FMath::InvSqrt(tr + float(1.f));
		this->W = float(float(0.5f) * (float(1.f) / InvS));
		s = float(0.5f) * InvS;

		this->X = ((M.M[1][2] - M.M[2][1]) * s);
		this->Y = ((M.M[2][0] - M.M[0][2]) * s);
		this->Z = ((M.M[0][1] - M.M[1][0]) * s);
	}
	else
	{

		int32 i = 0;

		if (M.M[1][1] > M.M[0][0])
			i = 1;

		if (M.M[2][2] > M.M[i][i])
			i = 2;

		static const int32 nxt[3] = { 1, 2, 0 };
		const int32 j = nxt[i];
		const int32 k = nxt[j];

		s = M.M[i][i] - M.M[j][j] - M.M[k][k] + float(1.0f);

		float InvS = FMath::InvSqrt(s);

		float qt[4];
		qt[i] = float(0.5f) * (float(1.f) / InvS);

		s = float(0.5f) * InvS;

		qt[3] = (M.M[j][k] - M.M[k][j]) * s;
		qt[j] = (M.M[i][j] + M.M[j][i]) * s;
		qt[k] = (M.M[i][k] + M.M[k][i]) * s;

		this->X = qt[0];
		this->Y = qt[1];
		this->Z = qt[2];
		this->W = qt[3];

		DiagnosticCheckNaN();
	}
}

FORCEINLINE FQuat::FQuat(const FRotator& R)
{
	FQuat Quat = R.Quaternion();
	X = float(Quat.X);
	Y = float(Quat.Y);
	Z = float(Quat.Z);
	W = float(Quat.W);
	DiagnosticCheckNaN();
}

FORCEINLINE FVector FQuat::operator*(const FVector& V) const
{
	return RotateVector(V);
}

inline FMatrix FQuat::operator*(const FMatrix& M) const
{
	FMatrix Result;
	FQuat VT, VR;
	FQuat Inv = Inverse();
	for (int32 I=0; I<4; ++I)
	{
		FQuat VQ(M.M[I][0], M.M[I][1], M.M[I][2], M.M[I][3]);
		VectorQuaternionMultiply(&VT, this, &VQ);
		VectorQuaternionMultiply(&VR, &VT, &Inv);
		Result.M[I][0] = VR.X;
		Result.M[I][1] = VR.Y;
		Result.M[I][2] = VR.Z;
		Result.M[I][3] = VR.W;
	}

	return Result;
}

FORCEINLINE FQuat::FQuat(EForceInit ZeroOrNot)
	:	X(0), Y(0), Z(0), W(ZeroOrNot == ForceInitToZero ? 0.0f : 1.0f)
{ }

FORCEINLINE FQuat::FQuat(float InX, float InY, float InZ, float InW)
	: X(InX)
	, Y(InY)
	, Z(InZ)
	, W(InW)
{
	static_assert(TIsFloatingPoint<float>::Value);
	DiagnosticCheckNaN();
}

FORCEINLINE FQuat::FQuat(FVector Axis, float AngleRad)
{
	const float half_a = 0.5f * AngleRad;
	float s, c;
	FMath::SinCos(&s, &c, half_a);

	X = s * Axis.X;
	Y = s * Axis.Y;
	Z = s * Axis.Z;
	W = c;

	DiagnosticCheckNaN();
}

FORCEINLINE FQuat FQuat::operator+(const FQuat& Q) const
{
	return FQuat(X + Q.X, Y + Q.Y, Z + Q.Z, W + Q.W);
}

FORCEINLINE FQuat FQuat::operator+=(const FQuat& Q)
{
	this->X += Q.X;
	this->Y += Q.Y;
	this->Z += Q.Z;
	this->W += Q.W;

	DiagnosticCheckNaN();

	return *this;
}

FORCEINLINE FQuat FQuat::operator-(const FQuat& Q) const
{
	return FQuat(X - Q.X, Y - Q.Y, Z - Q.Z, W - Q.W);
}

FORCEINLINE FQuat FQuat::operator-() const
{
	return FQuat(-X, -Y, -Z, -W);
}

FORCEINLINE bool FQuat::Equals(const FQuat& Q, float Tolerance) const
{
	return (FMath::Abs(X - Q.X) <= Tolerance && FMath::Abs(Y - Q.Y) <= Tolerance && FMath::Abs(Z - Q.Z) <= Tolerance && FMath::Abs(W - Q.W) <= Tolerance)
		|| (FMath::Abs(X + Q.X) <= Tolerance && FMath::Abs(Y + Q.Y) <= Tolerance && FMath::Abs(Z + Q.Z) <= Tolerance && FMath::Abs(W + Q.W) <= Tolerance);
}

FORCEINLINE bool FQuat::IsIdentity(float Tolerance) const
{
	return Equals(FQuat::Identity, Tolerance);
}

FORCEINLINE FQuat FQuat::operator-=(const FQuat& Q)
{
	this->X -= Q.X;
	this->Y -= Q.Y;
	this->Z -= Q.Z;
	this->W -= Q.W;

	DiagnosticCheckNaN();

	return *this;
}

FORCEINLINE FQuat FQuat::operator*(const FQuat& Q) const
{
	FQuat Result;
	VectorQuaternionMultiply(&Result, this, &Q);

	Result.DiagnosticCheckNaN();

	return Result;
}

FORCEINLINE FQuat FQuat::operator*=(const float Scale)
{
	X *= Scale;
	Y *= Scale;
	Z *= Scale;
	W *= Scale;

	DiagnosticCheckNaN();

	return *this;
}

FORCEINLINE FQuat FQuat::operator*(const float Scale) const
{
	return FQuat(Scale * X, Scale * Y, Scale * Z, Scale * W);
}

FORCEINLINE FQuat FQuat::operator/=(const float Scale)
{
	const float Recip = float(1.0f) / Scale;
	X *= Recip;
	Y *= Recip;
	Z *= Recip;
	W *= Recip;

	DiagnosticCheckNaN();

	return *this;
}

FORCEINLINE FQuat FQuat::operator/(const float Scale) const
{
	const float Recip = 1.0f / Scale;
	return FQuat(X * Recip, Y * Recip, Z * Recip, W * Recip);
}

FORCEINLINE bool FQuat::Identical(const FQuat* Q, const uint32 PortFlags) const
{
	return X == Q->X && Y == Q->Y && Z == Q->Z && W == Q->W;
}

FORCEINLINE bool FQuat::operator==(const FQuat& Q) const
{
	return X == Q.X && Y == Q.Y && Z == Q.Z && W == Q.W;
}

FORCEINLINE bool FQuat::operator!=(const FQuat& Q) const
{
	return X != Q.X || Y != Q.Y || Z != Q.Z || W != Q.W;
}

FORCEINLINE float FQuat::operator|(const FQuat& Q) const
{
	return X * Q.X + Y * Q.Y + Z * Q.Z + W * Q.W;
}

FORCEINLINE void FQuat::Normalize(float Tolerance)
{
	const float SquareSum = X * X + Y * Y + Z * Z + W * W;

	if (SquareSum >= Tolerance)
	{
		const float Scale = FMath::InvSqrt(SquareSum);

		X *= Scale;
		Y *= Scale;
		Z *= Scale;
		W *= Scale;
	}
	else
	{
		*this = FQuat::Identity;
	}
}

FORCEINLINE FQuat FQuat::GetNormalized(float Tolerance) const
{
	FQuat Result(*this);
	Result.Normalize(Tolerance);
	return Result;
}

FORCEINLINE bool FQuat::IsNormalized() const
{
	return (FMath::Abs(1.f - SizeSquared()) < THRESH_QUAT_NORMALIZED);
}

FORCEINLINE float FQuat::Size() const
{
	return FMath::Sqrt(X * X + Y * Y + Z * Z + W * W);
}

FORCEINLINE float FQuat::SizeSquared() const
{
	return (X * X + Y * Y + Z * Z + W * W);
}

FORCEINLINE float FQuat::GetAngle() const
{
	return float(2.0) * FMath::Acos(W);
}

FORCEINLINE void FQuat::ToAxisAndAngle(FVector& Axis, float& Angle) const
{
	Angle = (float)GetAngle();
	Axis = GetRotationAxis();
}

FORCEINLINE void FQuat::ToAxisAndAngle(FVector& Axis, double& Angle) const
{
	Angle = (double)GetAngle();
	Axis = GetRotationAxis();
}

FORCEINLINE FVector FQuat::GetRotationAxis() const
{
	const float SquareSum = X * X + Y * Y + Z * Z;
	if (SquareSum < SMALL_NUMBER)
	{
		return FVector::XAxisVector;
	}
	const float Scale = FMath::InvSqrt(SquareSum);
	return FVector(X * Scale, Y * Scale, Z * Scale);
}

inline float FQuat::AngularDistance(const FQuat& Q) const
{
	float InnerProd = X*Q.X + Y*Q.Y + Z*Q.Z + W*Q.W;
	return FMath::Acos((2 * InnerProd * InnerProd) - 1.f);
}

FORCEINLINE FVector FQuat::RotateVector(FVector V) const
{

	const FVector Q(X, Y, Z);
	const FVector TT = 2.f * FVector::CrossProduct(Q, V);
	const FVector Result = V + (W * TT) + FVector::CrossProduct(Q, TT);
	return Result;
}

FORCEINLINE FVector FQuat::UnrotateVector(FVector V) const
{
	const FVector Q(-X, -Y, -Z);
	const FVector TT = 2.f * FVector::CrossProduct(Q, V);
	const FVector Result = V + (W * TT) + FVector::CrossProduct(Q, TT);
	return Result;
}

FORCEINLINE FQuat FQuat::Inverse() const
{
	checkSlow(IsNormalized());

	return FQuat(-X, -Y, -Z, W);
}

FORCEINLINE void FQuat::EnforceShortestArcWith(const FQuat& OtherQuat)
{
	const float DotResult = (OtherQuat | *this);
	const float Bias = FMath::FloatSelect(DotResult, float(1.0f), float(-1.0f));

	X *= Bias;
	Y *= Bias;
	Z *= Bias;
	W *= Bias;
}

FORCEINLINE FVector FQuat::GetAxisX() const
{
	return RotateVector(FVector(1.f, 0.f, 0.f));
}

FORCEINLINE FVector FQuat::GetAxisY() const
{
	return RotateVector(FVector(0.f, 1.f, 0.f));
}

FORCEINLINE FVector FQuat::GetAxisZ() const
{
	return RotateVector(FVector(0.f, 0.f, 1.f));
}

FORCEINLINE FVector FQuat::GetForwardVector() const
{
	return GetAxisX();
}

FORCEINLINE FVector FQuat::GetRightVector() const
{
	return GetAxisY();
}

FORCEINLINE FVector FQuat::GetUpVector() const
{
	return GetAxisZ();
}

FORCEINLINE FVector FQuat::Vector() const
{
	return GetAxisX();
}

FORCEINLINE float FQuat::Error(const FQuat& Q1, const FQuat& Q2)
{
	const float cosom = FMath::Abs(Q1.X * Q2.X + Q1.Y * Q2.Y + Q1.Z * Q2.Z + Q1.W * Q2.W);
	return (FMath::Abs(cosom) < 0.9999999f) ? FMath::Acos(cosom)*(1.f / PI) : 0.0f;
}

FORCEINLINE float FQuat::ErrorAutoNormalize(const FQuat& A, const FQuat& B)
{
	FQuat Q1 = A;
	Q1.Normalize();

	FQuat Q2 = B;
	Q2.Normalize();

	return FQuat::Error(Q1, Q2);
}

FORCEINLINE FQuat FQuat::FastLerp(const FQuat& A, const FQuat& B, const float Alpha)
{

	const float DotResult = (A | B);
	const float Bias = FMath::FloatSelect(DotResult, float(1.0f), float(-1.0f));
	return (B * Alpha) + (A * (Bias * (1.f - Alpha)));
}

FORCEINLINE FQuat FQuat::FastBilerp(const FQuat& P00, const FQuat& P10, const FQuat& P01, const FQuat& P11, float FracX, float FracY)
{
	return FQuat::FastLerp(
		FQuat::FastLerp(P00,P10,FracX),
		FQuat::FastLerp(P01,P11,FracX),
		FracY
	);
}

FORCEINLINE bool FQuat::ContainsNaN() const
{
	return (!FMath::IsFinite(X) ||
			!FMath::IsFinite(Y) ||
			!FMath::IsFinite(Z) ||
			!FMath::IsFinite(W)
	);
}

template<> struct TCustomLerp< FQuat >
{
	enum { IsRequired = true };
	using QuatType = FQuat;

	template<class U>
	static FORCEINLINE_DEBUGGABLE QuatType Lerp(const QuatType& A, const QuatType& B, const U& Alpha)
	{
		return QuatType::Slerp(A, B, (float)Alpha);
	}

	template<class U>
	static FORCEINLINE_DEBUGGABLE QuatType BiLerp(const QuatType& P00, const QuatType& P10, const QuatType& P01, const QuatType& P11, const U& FracX, const U& FracY)
	{
		QuatType Result;

		Result = Lerp(
			QuatType::Slerp_NotNormalized(P00, P10, (float)FracX),
			QuatType::Slerp_NotNormalized(P01, P11, (float)FracX),
			(float)FracY
		);

		return Result;
	}

	template<class U>
	static FORCEINLINE_DEBUGGABLE QuatType CubicInterp(const QuatType& P0, const QuatType& T0, const QuatType& P1, const QuatType& T1, const U& A)
	{
		return QuatType::Squad(P0, T0, P1, T1, (float)A);
	}

};

FORCEINLINE FQuat FQuat::operator*=(const FQuat& Q)
{
	FQuat Result;
	VectorQuaternionMultiply(&Result, this, &Q);
	*this = Result;

	DiagnosticCheckNaN();

	return *this;
}
