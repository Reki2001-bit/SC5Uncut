static const unsigned char *glyph(char ch) {
  if (ch >= 'a' && ch <= 'z') ch -= 32;
  switch (ch) {
    case 65: { static const unsigned char g[7]={14,17,17,31,17,17,17}; return g; }
    case 66: { static const unsigned char g[7]={30,17,17,30,17,17,30}; return g; }
    case 67: { static const unsigned char g[7]={14,17,16,16,16,17,14}; return g; }
    case 68: { static const unsigned char g[7]={30,17,17,17,17,17,30}; return g; }
    case 69: { static const unsigned char g[7]={31,16,16,30,16,16,31}; return g; }
    case 70: { static const unsigned char g[7]={31,16,16,30,16,16,16}; return g; }
    case 71: { static const unsigned char g[7]={14,17,16,23,17,17,14}; return g; }
    case 72: { static const unsigned char g[7]={17,17,17,31,17,17,17}; return g; }
    case 73: { static const unsigned char g[7]={14,4,4,4,4,4,14}; return g; }
    case 74: { static const unsigned char g[7]={7,2,2,2,2,18,12}; return g; }
    case 75: { static const unsigned char g[7]={17,18,20,24,20,18,17}; return g; }
    case 76: { static const unsigned char g[7]={16,16,16,16,16,16,31}; return g; }
    case 77: { static const unsigned char g[7]={17,27,21,21,17,17,17}; return g; }
    case 78: { static const unsigned char g[7]={17,25,21,19,17,17,17}; return g; }
    case 79: { static const unsigned char g[7]={14,17,17,17,17,17,14}; return g; }
    case 80: { static const unsigned char g[7]={30,17,17,30,16,16,16}; return g; }
    case 81: { static const unsigned char g[7]={14,17,17,17,21,18,13}; return g; }
    case 82: { static const unsigned char g[7]={30,17,17,30,20,18,17}; return g; }
    case 83: { static const unsigned char g[7]={15,16,16,14,1,1,30}; return g; }
    case 84: { static const unsigned char g[7]={31,4,4,4,4,4,4}; return g; }
    case 85: { static const unsigned char g[7]={17,17,17,17,17,17,14}; return g; }
    case 86: { static const unsigned char g[7]={17,17,17,10,10,4,4}; return g; }
    case 87: { static const unsigned char g[7]={17,17,17,21,21,21,10}; return g; }
    case 88: { static const unsigned char g[7]={17,17,10,4,10,17,17}; return g; }
    case 89: { static const unsigned char g[7]={17,17,10,4,4,4,4}; return g; }
    case 90: { static const unsigned char g[7]={31,1,2,4,8,16,31}; return g; }
    case 48: { static const unsigned char g[7]={14,17,19,21,25,17,14}; return g; }
    case 49: { static const unsigned char g[7]={4,12,4,4,4,4,14}; return g; }
    case 50: { static const unsigned char g[7]={14,17,1,2,4,8,31}; return g; }
    case 51: { static const unsigned char g[7]={31,2,4,2,1,17,14}; return g; }
    case 52: { static const unsigned char g[7]={2,6,10,18,31,2,2}; return g; }
    case 53: { static const unsigned char g[7]={31,16,30,1,1,17,14}; return g; }
    case 54: { static const unsigned char g[7]={6,8,16,30,17,17,14}; return g; }
    case 55: { static const unsigned char g[7]={31,1,2,4,8,8,8}; return g; }
    case 56: { static const unsigned char g[7]={14,17,17,14,17,17,14}; return g; }
    case 57: { static const unsigned char g[7]={14,17,17,15,1,2,12}; return g; }
    case 91: { static const unsigned char g[7]={14,8,8,8,8,8,14}; return g; }
    case 93: { static const unsigned char g[7]={14,2,2,2,2,2,14}; return g; }
    case 58: { static const unsigned char g[7]={0,4,4,0,4,4,0}; return g; }
    case 46: { static const unsigned char g[7]={0,0,0,0,0,12,12}; return g; }
    case 43: { static const unsigned char g[7]={0,4,4,31,4,4,0}; return g; }
    case 45: { static const unsigned char g[7]={0,0,0,31,0,0,0}; return g; }
    case 47: { static const unsigned char g[7]={0,1,2,4,8,16,0}; return g; }
    case 32: { static const unsigned char g[7]={0,0,0,0,0,0,0}; return g; }
  }
  static const unsigned char blank[7]={0}; return blank;
}
