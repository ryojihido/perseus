// Run in source/ after building DoubleCluster.ppm with Perseus.cpp.
// g++ -std=c++17 -O3 Stages.cpp -o stages && ./stages
#define PERSEUS_STUDY
#include "Perseus.cpp"
int main(){
 const auto stars=catalog();
 for(auto &s:stars) deposit(s);
 constexpr int X=865,Y=914,A=1080,B=720;
 for(int step=1;step<=4;++step){
  ofstream out("stage"+to_string(step)+".ppm",ios::binary);
  out<<"P6\n"<<A<<" "<<B<<"\n255\n";
  if(step==4){
   ifstream image("DoubleCluster.ppm",ios::binary);
   string header;
   for(int n=0;n<3;n++)getline(image,header);
   if(!image||header!="255")return 1;
   auto start=image.tellg();
   for(int j=0;j<B;j++){
    char row[3*A];image.seekg(start+streamoff(((Y+j)*W+X)*3));
    if(!image.read(row,sizeof(row)))return 1;
    out.write(row,sizeof(row));
   }
   continue;
  }
  for(int y=Y;y<Y+B;y++)fill(&pixels[y][X],&pixels[y][X+A],RGB{});
  for(auto &s:stars){
   double x=s.x*scale+W*.5,y=s.y*scale+H*.5;
   double L=pow(10.,.316*(14.25-s.mag));
   double width=step==1?1.37:1.18+.11*log1p(L);
   RGB tint=step==1?RGB{1,1,1}:s.color;
   for(int j=max(Y,int(y)-16);j<min(Y+B,int(y)+17);j++)
    for(int i=max(X,int(x)-16);i<min(X+A,int(x)+17);i++)
     pixels[j][i]+=tint*((step==1?3.6:L)*exp(-.5*(sq(j+.5-y)+sq(i+.5-x))/sq(width)));
  }
  for(int j=Y;j<Y+B;j++)for(int i=X;i<X+A;i++){
   RGB bg=step==3?sample((i+.5-W*.5)/scale,(j+.5-H*.5)/scale,background):RGB{.00029,.00068,.00188};
   RGB p=pixels[j][i]+bg;
   for(double v:{p.r,p.g,p.b})out.put(char(int(255*pow(v/(1+v),.623)+.5)));
  }
 }
}
