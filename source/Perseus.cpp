// C++17. Build and run in the same folder as 2mass.csv.
// g++ -std=c++17 -O3 Perseus.cpp -o perseus && ./perseus
// convert DoubleCluster.ppm DoubleCluster.png
#include <iostream>
#include <fstream>
#include <sstream>
#include <cmath>
#include <algorithm>
#include <array>
#include <vector>
#include <iomanip>
using namespace std;
constexpr double pi=3.141592653589793, rad=pi/180;
constexpr int W=4500,H=3000;
constexpr double scale=W/65., roll=19*rad, dec0=57.14*rad, ra0=35.125;
double sq(double x){return x*x;}
double sat(double x){return clamp(x,0.,1.);}
struct RGB {
 float r=0,g=0,b=0;
 RGB operator*(float s)const{return {r*s,g*s,b*s};}
 RGB operator+(RGB a)const{return {r+a.r,g+a.g,b+a.b};}
 void operator+=(RGB a){*this=*this+a;}
};
RGB mix(RGB a,RGB b,float q){return a*(1-q)+b*q;}
RGB pixels[H][W];
using Bands=array<double,3>;
const Bands lambda={1.235,1.662,2.159}, zeroJy={1594.,1024.,666.7};
// Fit the *apparent* color temperature from a scaled Planck spectrum B_nu.
// The unknown angular size cancels by removing the mean log flux offset.
double temperature(Bands mag,Bands err){
 Bands l,w;
 for(int i=0;i<3;i++){
  l[i]=log(zeroJy[i])-.4*log(10.)*mag[i];
  w[i]=1/(sq(err[i])+sq(.04));
 }
 auto loss=[&](double T){
  double s=0,a=0,b=0;
  for(int i=0;i<3;i++){
   double d=l[i]+3*log(lambda[i])+log(expm1(14387.77/(lambda[i]*T)));
   s+=w[i];a+=w[i]*d;b+=w[i]*d*d;
  }
  return b-a*a/s;
 };
 double lo=1000,hi=40000;
 for(int k=0;k<32;k++){
  double a=(lo*2+hi)/3,b=(lo+hi*2)/3;
  if(loss(a)<loss(b))hi=b;else lo=a;
 }
 return (hi+lo)*.5;
}
struct Star{
 double ra,dec,x,y,T,J,K,mag;
 string qual;
 RGB color;
};
// Temperature-stretched false color. Short J is blue and long Ks is red.
// Keep a contribution from the observed H-band departure from the continuum.
RGB palette(double T,Bands m){
 double v=clamp(4600./T-.15,.0,3.);
 double stops[]={0,.68,1.04,1.34,1.67,2.1,3.};
 RGB c[]={{.125,.44,1.6},{.23,.66,1.55},{.63,.85,1.3},{1.08,.83,.58},{1.48,.48,.105},{1.64,.178,.045},{1.6,.069,.04}};
 int k=1;
 while(k<6 && v>stops[k])k++;
 RGB a=mix(c[k-1],c[k],(v-stops[k-1])/(stops[k]-stops[k-1]));
 a.g*=clamp(pow(10.,.32*(.41*m[0]+.59*m[2]-m[1]-.075)),.78,1.23);
 return a;
}
vector<Star> catalog(){
 ifstream f("2mass.csv");string s;
 if(!getline(f,s))throw runtime_error("Missing 2mass.csv");
 vector<Star> list;
 while(getline(f,s)){
  if(!s.empty()&&s.back()=='\r')s.pop_back();
  istringstream row(s);string c[10];
  for(auto &v:c)getline(row,v,',');
  if(c[9]!="000" || c[8].size()!=3 || c[8].find_first_not_of("ABCDE")!=string::npos)continue;
  double ra=stod(c[0]),dec=stod(c[1]);
  double a=(ra-ra0)*rad,d=dec*rad;
  double z=sin(dec0)*sin(d)+cos(dec0)*cos(d)*cos(a);
  double west=-cos(d)*sin(a)/z*60/rad;
  double south=(sin(dec0)*cos(d)*cos(a)-cos(dec0)*sin(d))/z*60/rad;
  double x=cos(roll)*west-sin(roll)*south,y=sin(roll)*west+cos(roll)*south;
  Bands m,err;
  for(int i=0;i<3;i++){
   m[i]=stod(c[2+i]);err[i]=c[5+i].empty()?.3:stod(c[5+i]);
  }
  double T=temperature(m,err);
  list.push_back({ra,dec,x,y,T,m[0],m[2],.22*m[0]+.31*m[1]+.47*m[2],c[8],palette(T,m)});
 }
 return list;
}
// Two projected source-density maps (per square arcminute), Gaussian KDE.
constexpr int D=800;
struct Field{float all=0,bright=0;RGB glow;};
Field field[D][D];
void deposit(const Star &s){
 double x0=s.x*10+D/2,y0=s.y*10+D/2;
 double sigma=1.22, norm=1/(2*pi*sigma*sigma);
 for(int j=max(0,int(y0)-46);j<=min(D-1,int(y0)+46);j++)
 for(int i=max(0,int(x0)-46);i<=min(D-1,int(x0)+46);i++){
  double rr=.01*(sq(i-x0)+sq(j-y0));
  double k=norm*exp(-rr/(2*sigma*sigma));
  auto &f=field[j][i];
  f.all+=k;
  if(s.J<13.5)f.bright+=k;
  f.glow+=s.color*(k*min(26.,pow(10.,.205*(12.-s.mag))));
 }
}
template<class Func> auto sample(double x,double y,Func read){
 double a=x*10+D/2,b=y*10+D/2;
 int i=int(a),j=int(b);a-=i;b-=j;
 return (read(field[j][i])*(1-a)+read(field[j][i+1])*a)*(1-b)+
        (read(field[j+1][i])*(1-a)+read(field[j+1][i+1])*a)*b;
}
RGB background(Field f){
 return RGB{.00029,.00068,.00188}+RGB{.00015,.00015,.00024}*f.all+
        RGB{.0019,.0046,.0117}*pow(f.bright,1.98)+f.glow*.00165;
}
// Stylized point spread function with a compact core, Moffat wings,
// scattered light and three pairs of chromatic diffraction rays.
void draw(const Star &s){
 double x0=s.x*scale+W*.5,y0=s.y*scale+H*.5;
 double L=pow(10.,.316*(14.25-s.mag));
 double p=log1p(L),sigma=.96+.08*p;
 double radius=min(950.,ceil(9+11*sqrt(L)));
 if(x0 < -radius || y0 < -radius || x0>W+radius || y0>H+radius)return;
 RGB c=s.color,core=mix(c,{1,1,1},.085);
 for(int j=max(0,int(y0-radius));j<=min(H-1,int(y0+radius));j++)
 for(int i=max(0,int(x0-radius));i<=min(W-1,int(x0+radius));i++){
  double dx=i+.5-x0,dy=j+.5-y0,u=dx*dx+dy*dy;
  if(u>radius*radius)continue;
  double r=sqrt(u),v=u/(sigma*sigma);
  double a=exp(-v*.5)+.09/sq(1+v*.146);
  double halo=.008/(1+v*.031)*exp(-r/(6+2.9*p))+.00018/(1+u/1100)*exp(-r/(9+10*p));
  double rings=.055*exp(-v*.023)*sq(cos(1.29*sqrt(v)+.38))/(1+v*.33);
  a+=rings;
  double taper=sq(sat(4*(1-r/radius)));
  RGB value=(core*a+c*halo)*(L*taper);
  if(L>20 && r>2){
   double xx=dx*.985585+dy*.169182,yy=dy*.985585-dx*.169182;
   double off=min(abs(xx),abs(.5*abs(xx)-.8660254*abs(yy)));
   double w=.79+.002*r;
   if(off<6*w){
    double amp=.019*L*taper*exp(-r/(5+.64*p*p))/(1+u/430);
    double line=exp(-.5*sq(off/w))+.1*exp(-.08*sq(off/w));
    auto ray=[&](double period){return float(amp*line*(.67+.23*cos(r/period)+.1*cos(r*2.73/period)));};
    value+=RGB{c.r*ray(2.65),c.g*ray(2.04),c.b*ray(1.53)};
   }
  }
  pixels[j][i]+=value;
 }
}
#ifndef PERSEUS_STUDY
int main(){
 auto list=catalog();
 for(auto &s:list)deposit(s);
 // Ancillary grayscale raster for the interactive density layer.
 ofstream density("density.pgm",ios::binary);
 density<<"P5\n900 600\n255\n";
 for(int j=0;j<600;j++)for(int i=0;i<900;i++){
  double val=sample(((i+.5)*5-W*.5)/scale,((j+.5)*5-H*.5)/scale,[](Field f){return f.bright;});
  density.put(char(int(sat(val/4.1)*255+.5)));
 }
 ofstream table("sources.csv");
 table<<"ra_deg,dec_deg,x_pixel,y_pixel,T_color_K,J,Ks,quality,all_per_arcmin2,Jlt13.5_per_arcmin2\n"<<fixed;
 int count=0;
 vector<double> Ts;
 for(auto &s:list){
  draw(s);
  if(abs(s.x*scale)>=W*.5||abs(s.y*scale)>=H*.5)continue;
  count++;
  Ts.push_back(s.T);
  table<<setprecision(6)<<s.ra<<','<<s.dec<<','<<setprecision(2)<<s.x*scale+W*.5<<','<<s.y*scale+H*.5<<','<<round(s.T)<<','<<setprecision(3)<<s.J<<','<<s.K<<','<<s.qual<<','
       <<sample(s.x,s.y,[](Field f){return f.all;})<<','<<sample(s.x,s.y,[](Field f){return f.bright;})<<'\n';
 }
 sort(Ts.begin(),Ts.end());
 cerr<<"selected "<<list.size()<<" in frame "<<count<<" T 10/50/90% ";
 for(int k:{1,5,9})cerr<<Ts[Ts.size()*k/10]<<' ';
 cerr<<"\n";
 for(int sign:{-1,1}){
  Field peak;int x=0,y=0;
  for(int j=220;j<580;j++)for(int i=110;i<690;i++)if((i-400)*sign>0&&field[j][i].bright>peak.bright){peak=field[j][i];x=i;y=j;}
  cerr<<"bright peak "<<(x-400)*.1<<' '<<(y-400)*.1<<" bright "<<peak.bright<<" all "<<peak.all<<'\n';
 }
 ofstream out("DoubleCluster.ppm",ios::binary);
 out<<"P6\n"<<W<<" "<<H<<"\n255\n";
 for(int j=0;j<H;j++)for(int i=0;i<W;i++){
  RGB a=pixels[j][i]+sample((i+.5-W*.5)/scale,(j+.5-H*.5)/scale,background);
  // Subtle shared luminance grain, independent of point positions.
  unsigned h=unsigned(j*W+i)*0x9e3779b9u;
  h^=h>>16;h*=0x85ebca6bu;h^=h>>13;
  double grain=((h&255)+int((h>>8)&255)+int((h>>16)&255)-382.5)*.000036;
  for(double z:{a.r,a.g,a.b}){
   double f=pow(z/(1+z),.623);
   out.put(char(int(255*sat(f+grain)+.5)));
  }
 }
}
#endif
