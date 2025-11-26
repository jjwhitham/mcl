/*
	Montgomery class for test
*/
class Montgomery {
	typedef mcl::Unit Unit;
	std::vector<Unit> v_;
public:
	mpz_class1 mp;
	mpz_class1 mR; // (1 << (N * 64)) % p
	mpz_class1 mR2; // (R * R) % p
	Unit rp; // rp * p = -1 mod M = 1 << 64
	size_t N;
	size_t W;
	const Unit *p;
	bool isFullBit;
	Montgomery() {}
	static Unit getLow(const mpz_class1& x)
	{
		if (x == 0) return 0;
		return mcl::gmp::getUnit(x, 0);
	}
	void put() const
	{
		std::cout << std::hex;
		std::cout << "p=0x" << mp << std::endl;
		printf("W=%zd\n", W);
		printf("N=%zd\n", N);
		std::cout << "R=0x" << mR << std::endl;
		std::cout << "R2=0x" << mR2 << std::endl;
		std::cout << "rp=0x" << rp << std::endl;
	}
	explicit Montgomery(const mpz_class1& _p, size_t _w = 0)
	{
		W = _w == 0 ? MCL_UNIT_BIT_SIZE : _w;
		mp = _p;
		N = mcl::roundUp(mcl::gmp::getBitSize(_p), W);
		mR = 1;
		mR = (mR << (N * W)) % mp;
		mR2 = (mR * mR) % mp;
		v_.resize(N + 1);
		Unit *base = &v_[1];
		mcl::gmp::getArray(base, N, _p);
		base[-1] = rp = mcl::bint::getMontgomeryCoeff(base[0], W);
		p = base;
		isFullBit = p[N - 1] >> (W - 1);
	}

	void toMont(mpz_class1& x) const { toMont(x, x); }
	void fromMont(mpz_class1& x) const { fromMont(x, x); }
	mpz_class1 toMont(const mpz_class1& x) const { mpz_class1 y; toMont(y, x); return y; }
	mpz_class1 fromMont(const mpz_class1& x) const { mpz_class1 y; fromMont(y, x); return y; }
	void toMont(mpz_class1& mx, const mpz_class1& x) const
	{
		mul(mx, x, mR2);
	}
	void fromMont(mpz_class1& x, const mpz_class1& mx) const
	{
		mul(x, mx, 1);
	}

	void mul(mpz_class1& z, const mpz_class1& x, const mpz_class1& y) const
	{
#if 1
		if (x == 0 || y == 0) {
			z = 0;
			return;
		}
#if 1
		mpz_class1 mask = 1;
		mask <<= W;
		mask -= 1;
		mpz_class1 c = 0;
		mpz_class1 q;
		for (size_t i = 0; i < N; i++) {
			c += x * ((y >> (W * i)) & mask);
			q = ((c & mask) * rp) & mask;
			c += q * mp;
			c >>= W;
		}
#else
		const size_t ySize = mcl::gmp::getUnitSize(y);
		mpz_class1 c = x * mcl::gmp::getUnit(y, 0);
		Unit q = mcl::gmp::getUnit(c, 0) * rp;
		c += mp * q;
		c >>= sizeof(Unit) * 8;
		for (size_t i = 1; i < N; i++) {
			if (i < ySize) {
				c += x * mcl::gmp::getUnit(y, i);
			}
			Unit q = mcl::gmp::getUnit(c, 0) * rp;
			c += mp * q;
			c >>= W;
		}
#endif
		if (c >= mp) {
			std::cout << "over\nx=" << x << ", y=" << y << std::endl;
			c -= mp;
		}
		z = c;
#else
		mod(z, x * y);
#endif
	}
	void mod(mpz_class1& z, const mpz_class1& xy) const
	{
		z = xy;
		for (size_t i = 0; i < N; i++) {
			Unit q = getLow(z) * rp;
			mpz_class1 t;
			mcl::gmp::set(t, q);
			z += mp * t;
			z >>= sizeof(Unit) * 8;
		}
		if (z >= mp) {
			z -= mp;
		}
	}
};

