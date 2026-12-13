"""Rebuild mesh data from a trusted checkout of sbf-developer/game at cfcc603."""
import base64, os, struct, sys
from pathlib import Path
from playwright.sync_api import sync_playwright

root = Path(__file__).resolve().parents[1] / "Content/Atlas"
source = Path(sys.argv[1]).resolve()
for name in ("surfaces","portraits","fabrics"):
    data = (source/"assets"/(name+".js")).read_text().split("base64,")[1].split('"')[0]
    (root/(name+".jpg")).write_bytes(base64.b64decode(data))
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=os.getenv("CHROMIUM"),args=["--no-sandbox","--enable-unsafe-swiftshader"])
    pg = browser.new_page(viewport={"width":480,"height":280})
    pg.goto((source/"index.html").as_uri())
    pg.wait_for_function("chunks.size>0")
    samples = [(i,j) for i in range(-500,501,23) for j in range(-350,351,27)]
    samples += [(-12,10),(-64,64),(6,-15),(25,-14),(16,-17)]
    heights = pg.evaluate("p=>p.map(([u,v])=>ground(u,v))",samples)
    with (root.parents[1]/"Tests/heights.csv").open("w") as out:
        for (u,v),h in zip(samples,heights):
            out.write(f"{u},{v},{h:.9f}\n")
    names=pg.evaluate("""()=>{
    window.library={Hatchet:gear[3],Sword:gear[4],Bow:gear[5],Rifle:gear[6],Ranger:hero.children[0],Wing:wing,Ship:brig,Boat:vessel}
    for(let i=0;i<4;i++){library['Joint'+i]=limbs[i];library['End'+i]=limbs[i].children[0];library['Resident'+i]=villager(i+1)}
    for(let name of ['Wolf','Tiger','Stag','Gull'])library[name]=creature(name)
    for(let [name,fn] of Object.entries({
      Fir:()=>pine(0,0,0,7,0x235444),Maple:()=>maple(0,0,0,6,0x54863b),
      Palm:()=>palm(0,0,0,6),Rock:()=>boulder(0,0,0,1.3),
      Inn:()=>drawHouse(0,ground(0,0),0,'Hearth inn',0),
      Library:()=>drawHouse(0,ground(0,0),0,'Royal library',2),
      Keep:()=>citadel(0,0,0,0),Market:()=>stall(0,0,0,0)})){
      fn();library[name]=mesh()
      if(['Inn','Library'].includes(name))library[name].geometry.translate(0,-ground(0,0),0)
    }
    return Object.keys(library)
    }""")
    for name in names:
        if len(sys.argv)>2 and name not in sys.argv[2:]: continue
        rows=pg.evaluate("""name=>{
        let root=library[name],ret=[]
        root.updateWorldMatrix(true,true)
        let inv=root.matrixWorld.clone().invert()
        root.traverse(o=>{
          if(!o.isMesh||(!o.visible&&o!==root))return
          if(name==="Ship"&&o!==root.children[0])return
          if(name.startsWith("Joint")&&o!==root)return
          let {position:p,color:c,portraitUV:uv}=o.geometry.attributes
          if(!c)return
          let mat=inv.clone().multiply(o.matrixWorld)
          for(let i=0;i<p.count;i++){
           let v=new T.Vector3().fromBufferAttribute(p,i).applyMatrix4(mat)
           ret.push([v.x,v.y,v.z,c.getX(i),c.getY(i),c.getZ(i),uv?.getX(i)||0,uv?.getY(i)||0,uv?.getZ(i)||0])
          }
        })
        return ret
        }""",name)
        # Local forward is -Z for humans, +Z for wildlife. Units are centimetres.
        verts,indices={},[]
        for x,y,z,r,g,b,u,v,flag in rows:
            row=struct.pack("<fffBBBBHH",-z*100,x*100,y*100,
                *(round(255*min(1,max(0,a))) for a in (r,g,b)),
                255 if flag<0 else round(127*flag),round(65535*u),round(65535*(1-v)))
            indices.append(verts.setdefault(row,len(verts)))
        assert verts and len(indices)%3==0 and len(verts)<65536
        with (root/(name+".evm")).open("wb") as out:
            out.write(struct.pack("<4sII",b"EVM1",len(verts),len(indices)))
            out.writelines(verts)
            out.write(struct.pack(f"<{len(indices)}H",*indices))
        print(name,len(verts))
    browser.close()
