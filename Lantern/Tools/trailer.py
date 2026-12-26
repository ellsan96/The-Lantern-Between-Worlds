"""blender -b --factory-startup -P trailer.py -- <frames folder> <sounds folder> <out.mp4>   cuts the trailer together: frames, title, music"""
import bpy,sys,os,glob
FR,SND,OUT=sys.argv[sys.argv.index('--')+1:][:3]; fs=sorted(os.path.basename(f) for f in glob.glob(os.path.join(FR,'f*.png'))); N=len(fs); print('FRAMES',N)
CUT=[42,82,122,162,198,234]; sc=bpy.context.scene; sc.render.fps=30; sc.frame_start=1; sc.frame_end=N; se=sc.sequence_editor_create(); S=se.strips
im=S.new_image('film',os.path.join(FR,fs[0]),1,1); [im.elements.append(f) for f in fs[1:]]; im.frame_final_duration=N
def key(o,p,ks):
    for f,v in ks: setattr(o,p,v); o.keyframe_insert(p,frame=f)
im.blend_type='ALPHA_OVER'; key(im,'blend_alpha',[(1,0),(9,1),(N-12,1),(N,0)])
def text(t,ch,size,y,a,col=(1,.93,.76,1)):
    x=S.new_effect(name=t[:8],type='TEXT',channel=ch,frame_start=a,length=N-a+1); x.text=t; x.font=bpy.data.fonts.load(FONT); x.font_size=size; x.color=col; x.location=(.5,y); x.anchor_x='CENTER'; x.anchor_y='CENTER'; x.use_shadow=True; x.shadow_color=(.05,.02,.05,.85); x.blend_type='ALPHA_OVER'; key(x,'blend_alpha',[(a,0),(a+10,1),(N-10,1),(N,0)]); return x
FONT='C:/Windows/Fonts/segoeprb.ttf'; text('The Lantern Between Worlds',3,112,.60,CUT[-1]+8)
def snd(n,ch,at,vol,fade=None,offset=0):
    s=S.new_sound(n,os.path.join(SND,'S_'+n+'.wav'),ch,at-offset); s.volume=vol
    if offset: s.frame_offset_start=offset
    if s.frame_final_end>N+1: s.frame_final_end=N+1
    if fade: key(s,'volume',fade)
snd('Music_village',5,1,.9,[(1,.0),(8,.9),(CUT[4]-4,.9),(CUT[4]+4,.12),(CUT[5]-2,.12),(CUT[5]+6,.8),(N-20,.8),(N,0)]); snd('Birds',6,1,.35); snd('Glide',7,CUT[2],.5); snd('Spark',8,CUT[3]+4,.6); snd('Moan',9,CUT[4],.8); snd('BigBell',10,CUT[5]+2,.8)
r=sc.render; r.resolution_x,r.resolution_y,r.resolution_percentage=1920,1080,100; sc.view_settings.view_transform='Standard'; sc.sequencer_colorspace_settings.name='sRGB'; r.use_sequencer=True
if hasattr(r.image_settings,'media_type'): r.image_settings.media_type='VIDEO'
r.image_settings.file_format='FFMPEG'; f=r.ffmpeg; f.format='MPEG4'; f.codec='H264'; f.constant_rate_factor='HIGH'; f.ffmpeg_preset='GOOD'; f.audio_codec='AAC'; f.audio_bitrate=192; r.filepath=OUT
bpy.ops.render.render(animation=True); print('TRAILER',os.path.getsize(OUT)//1024,'KB')
