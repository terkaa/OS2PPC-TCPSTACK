
/* prototypes to avoid warnings */

unsigned long * add(unsigned long[], unsigned long[], unsigned long[]);
unsigned long * zero(unsigned long[]);
unsigned long * copy(unsigned long[], unsigned long[]);
long zcheck(unsigned long[]);
long eqarr(unsigned long[], unsigned long[]);
void mult15c(unsigned long, unsigned long, unsigned long, unsigned long, unsigned long,
		unsigned long, unsigned long[]);
void mult15c20xred(unsigned long, unsigned long[], unsigned long[]);
unsigned long * mult55c(unsigned long[], unsigned long[], unsigned long[]);
void setup_sqtab(void);
unsigned long * squarea(unsigned long[], unsigned long[]);
unsigned long * reduce155a(unsigned long[]);
unsigned long * modmult(unsigned long[], unsigned long[], unsigned long[]);
unsigned long * modmultk(unsigned long, unsigned long[], unsigned long[]);
unsigned long * modsqr(unsigned long[], unsigned long[]);
unsigned long * modpow(unsigned long[], unsigned long[], unsigned long,
	unsigned long[], unsigned long[]);
unsigned long * modrsh(unsigned long[], unsigned long);
unsigned long modinvh2(unsigned long[], unsigned long[], unsigned long[]);
unsigned long * modinvh2wrap(unsigned long[], unsigned long[], unsigned long[]);
void quadsetup(unsigned long);
unsigned long * quadsolvec(unsigned long[], unsigned long[]);
unsigned long lowbitprod(unsigned long[], unsigned long[]);
unsigned long * a6calc(unsigned long[], unsigned long[]);
long ptinf(unsigned long[], unsigned long[]);
unsigned long * EdoubleC(unsigned long[], unsigned long[], 
	unsigned long[], unsigned long[]);
unsigned long * Eadd(unsigned long[], unsigned long[], 
	unsigned long[], unsigned long[], unsigned long[], unsigned long[]);
unsigned long * Esub(unsigned long[], unsigned long[], 
	unsigned long[], unsigned long[], unsigned long[], unsigned long[]);
unsigned long * Epowa(unsigned long[], unsigned long[], unsigned long[], unsigned long,
	unsigned long[], unsigned long[], unsigned long[], unsigned long[]);
unsigned long * Epowb(unsigned long[], unsigned long[], unsigned long[], unsigned long,
	unsigned long[], unsigned long[], unsigned long[], unsigned long[]);
unsigned long * Epowknown(unsigned long[][DEGW], unsigned long[], unsigned long,
	unsigned long[], unsigned long[], unsigned long[], unsigned long[], 
	unsigned long[], unsigned long[]);
void  testecv(long);
void  testdhtm(long);
void DheckxKnown(unsigned long * ,unsigned long * , unsigned long * );
void Dheckx(unsigned long *,unsigned long *, unsigned long *,
                unsigned long *, unsigned long *);






