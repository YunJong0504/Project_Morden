import unreal as u, json, pathlib, traceback
out=pathlib.Path(u.Paths.project_saved_dir())/'EndingConnection'
result={}
try:
    for name,path,expected in (
      ('ending','/Game/ProjectMorden/Cinematics/Ending_20261227/LS_Ending_v22',{'MUS_Ending_v09','SW_Ending_SFX_v4'}),
      ('epilogue','/Game/ProjectMorden/Cinematics/Epilogue_20261226/LS_Epilogue_v01',set())):
        seq=u.load_asset(path)
        assert seq
        tracks=[]
        for tr in seq.get_tracks():
            if isinstance(tr,u.MovieSceneAudioTrack):
                for sect in tr.get_sections():
                    snd=sect.get_sound()
                    if snd:tracks.append({'asset':snd.get_path_name(),'start_frame':sect.get_start_frame()})
        rate=seq.get_display_rate()
        dur=(seq.get_playback_end()-seq.get_playback_start())/(rate.numerator/rate.denominator)
        result[name]={'audio_tracks':tracks,'duration':dur}
        assert expected=={t['asset'].rsplit('.',1)[-1] for t in tracks}
        assert all(t['start_frame']==0 for t in tracks)
    for name,path,expected in (
      ('credits_music','/Game/ProjectMorden/Audio/Music_20261225/MUS_Credits_v06',60),
      ('epilogue_sound','/Game/ProjectMorden/Audio/Temp/SW_Epilogue_SFX_v2',8.7)):
        sound=u.load_asset(path)
        assert sound
        dur=sound.get_editor_property('duration')
        result[name]={'asset':sound.get_path_name(),'duration':dur}
        assert abs(dur-expected)<.1,(name,dur)
    result['pass']=True
except Exception:
    result['error']=traceback.format_exc()
    u.log_error(result['error'])
(out/'ending_assets.json').write_text(json.dumps(result,indent=2),encoding='utf8')
u.log('ENDING_ASSETS '+str(result.get('pass',False)))
