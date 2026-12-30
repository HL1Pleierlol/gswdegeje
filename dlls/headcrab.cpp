/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   This source code contains proprietary and confidential information of
*   Valve LLC and its suppliers.  Access to this code is restricted to
*   persons who have executed a written SDK license with Valve.  Any access,
*   use or distribution of this code by or to any unlicensed person is illegal.
*
****/
//=========================================================
// headcrab.cpp - ground gun-toting head
//=========================================================

#include	"extdll.h"
#include	"util.h"
#include	"cbase.h"
#include	"monsters.h"
#include	"schedule.h"
#include	"weapons.h"
#include	"soundent.h"
#include	"game.h"

#define		HC_AE_SHOOT		( 3 )

Task_t tlHCRangeAttack1[] =
{
	{ TASK_STOP_MOVING, (float)0 },
	{ TASK_RANGE_ATTACK1, (float)0 },
	{ TASK_SET_ACTIVITY, (float)ACT_IDLE },
};

Schedule_t slHCRangeAttack1[] =
{
	{
		tlHCRangeAttack1,
		ARRAYSIZE( tlHCRangeAttack1 ),
		bits_COND_NEW_ENEMY |
		bits_COND_ENEMY_DEAD |
		bits_COND_ENEMY_OCCLUDED,
		0,
		"HCRangeAttack1"
	},
};

class CHeadCrab : public CBaseMonster
{
public:
	void Spawn( void );
	void Precache( void );
	void RunTask( Task_t *pTask );
	void StartTask( Task_t *pTask );
	void SetYawSpeed( void );
	Vector Center( void );
	Vector BodyTarget( const Vector &posSrc );
	void PainSound( void );
	void DeathSound( void );
	void IdleSound( void );
	void AlertSound( void );
	void PrescheduleThink( void );
	int  Classify( void );
	void HandleAnimEvent( MonsterEvent_t *pEvent );
	BOOL CheckRangeAttack1( float flDot, float flDist );
	BOOL CheckRangeAttack2( float flDot, float flDist );
	int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType );
	void Killed( entvars_t *pevAttacker, int iGib );
	void ShootPistol( void );

	virtual int GetVoicePitch( void ) { return 100; }
	virtual float GetSoundVolue( void ) { return 1.0f; }
	Schedule_t* GetScheduleOfType( int Type );

	float m_flNextFireTime;
	BOOL m_bFiredThisAttack;

	CUSTOM_SCHEDULES

	static const char *pAlertSounds[];
	static const char *pPainSounds[];
	static const char *pDeathSounds[];
};

LINK_ENTITY_TO_CLASS( monster_headcrab, CHeadCrab )

DEFINE_CUSTOM_SCHEDULES( CHeadCrab )
{
	slHCRangeAttack1,
};

IMPLEMENT_CUSTOM_SCHEDULES( CHeadCrab, CBaseMonster )

const char *CHeadCrab::pAlertSounds[] =
{
	"headcrab/ba_alert1.wav",
};

const char *CHeadCrab::pPainSounds[] =
{
	"headcrab/ba_pain1.wav",
	"headcrab/ba_pain2.wav",
};

const char *CHeadCrab::pDeathSounds[] =
{
	"headcrab/ba_die1.wav",
	"headcrab/ba_die2.wav",
};

int CHeadCrab::Classify( void )
{
	return CLASS_ALIEN_PREY;
}

Vector CHeadCrab::Center( void )
{
	return Vector( pev->origin.x, pev->origin.y, pev->origin.z + 12.0f );
}

Vector CHeadCrab::BodyTarget( const Vector &posSrc ) 
{ 
	return Center();
}

void CHeadCrab::SetYawSpeed( void )
{
	pev->yaw_speed = 360;
}

void CHeadCrab::PrescheduleThink( void )
{
	CBaseMonster::PrescheduleThink();

	if( m_hEnemy != 0 && m_hEnemy->IsAlive() )
	{
		MakeIdealYaw( m_hEnemy->pev->origin );
		ChangeYaw( 360 );
	}
}

void CHeadCrab::ShootPistol( void )
{
	if( m_bFiredThisAttack )
		return;

	m_bFiredThisAttack = TRUE;
	m_flNextFireTime = gpGlobals->time + 0.83f;

	UTIL_MakeVectors( pev->angles );

	Vector vecShootOrigin = pev->origin + Vector( 0, 0, 14 ) + gpGlobals->v_forward * 14.0f + gpGlobals->v_right * -6.0f;
	Vector vecShootDir = ShootAtEnemy( vecShootOrigin );
	Vector angDir = UTIL_VecToAngles( vecShootDir );

	float flPitch = angDir.x;
	if( flPitch > 180.0f )
		flPitch -= 360.0f;

	SetBlending( 0, flPitch );
	pev->effects |= EF_MUZZLEFLASH;

	TraceResult tr;
	Vector vecSpreadDir = vecShootDir + gpGlobals->v_right * RANDOM_FLOAT( -0.02f, 0.02f ) + gpGlobals->v_up * RANDOM_FLOAT( -0.02f, 0.02f );
	UTIL_TraceLine( vecShootOrigin, vecShootOrigin + vecSpreadDir * 2048.0f, dont_ignore_monsters, ENT( pev ), &tr );

	if( tr.flFraction < 1.0f && tr.pHit )
	{
		CBaseEntity *pHit = CBaseEntity::Instance( tr.pHit );
		if( pHit )
		{
			ClearMultiDamage();
			pHit->TraceAttack( pev, gSkillData.headcrabDmgBite, vecSpreadDir, &tr, DMG_BULLET );
			ApplyMultiDamage( pev, pev );
		}
		DecalGunshot( &tr, BULLET_MONSTER_9MM );
	}

	EMIT_SOUND_DYN( ENT( pev ), CHAN_WEAPON, "headcrab/ba_shoot1.wav", 1.0f, ATTN_NORM, 0, 95 + RANDOM_LONG( 0, 10 ) );
	CSoundEnt::InsertSound( bits_SOUND_COMBAT, pev->origin, 384, 0.3f );
}

void CHeadCrab::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch( pEvent->event )
	{
	case HC_AE_SHOOT:
		ShootPistol();
		break;
	default:
		CBaseMonster::HandleAnimEvent( pEvent );
		break;
	}
}

void CHeadCrab::Spawn()
{
	Precache();

	SET_MODEL( ENT( pev ), "models/headcrab.mdl" );
	UTIL_SetSize( pev, Vector( -12, -12, 0 ), Vector( 12, 12, 24 ) );

	pev->solid			= SOLID_SLIDEBOX;
	pev->movetype		= MOVETYPE_STEP;
	m_bloodColor		= BLOOD_COLOR_RED;
	pev->effects		= 0;
	pev->health			= gSkillData.headcrabHealth;
	pev->view_ofs		= Vector( 0, 0, 16 );
	pev->yaw_speed		= 360;
	m_flFieldOfView		= 0.5f;
	m_MonsterState		= MONSTERSTATE_NONE;
	m_flNextFireTime	= 0.0f;
	m_bFiredThisAttack	= FALSE;

	MonsterInit();
}

void CHeadCrab::Precache()
{
	PRECACHE_SOUND_ARRAY( pAlertSounds );
	PRECACHE_SOUND_ARRAY( pPainSounds );
	PRECACHE_SOUND_ARRAY( pDeathSounds );
	PRECACHE_SOUND( "headcrab/ba_shoot1.wav" );

	PRECACHE_MODEL( "models/headcrab.mdl" );
}

void CHeadCrab::RunTask( Task_t *pTask )
{
	switch( pTask->iTask )
	{
	case TASK_RANGE_ATTACK1:
		{
			if( m_hEnemy != 0 )
			{
				MakeIdealYaw( m_hEnemy->pev->origin );
				ChangeYaw( 360 );

				Vector vecDir = ( m_vecEnemyLKP - ( pev->origin + Vector( 0, 0, 14 ) ) ).Normalize();
				Vector angDir = UTIL_VecToAngles( vecDir );
				float flPitch = angDir.x;
				if( flPitch > 180.0f )
					flPitch -= 360.0f;
				SetBlending( 0, flPitch );
			}

			if( m_fSequenceFinished || gpGlobals->time >= m_flNextFireTime )
			{
				if( !m_bFiredThisAttack )
					ShootPistol();

				TaskComplete();
				m_IdealActivity = ACT_IDLE;
			}
			break;
		}
	default:
		{
			CBaseMonster::RunTask( pTask );
		}
	}
}

void CHeadCrab::StartTask( Task_t *pTask )
{
	m_iTaskStatus = TASKSTATUS_RUNNING;

	switch( pTask->iTask )
	{
	case TASK_RANGE_ATTACK1:
		{
			m_bFiredThisAttack = FALSE;
			m_IdealActivity = ACT_RANGE_ATTACK1;
			ShootPistol();
			break;
		}
	default:
		{
			CBaseMonster::StartTask( pTask );
		}
	}
}

BOOL CHeadCrab::CheckRangeAttack1( float flDot, float flDist )
{
	if( gpGlobals->time >= m_flNextFireTime && flDist <= 2048.0f )
	{
		return TRUE;
	}
	return FALSE;
}

BOOL CHeadCrab::CheckRangeAttack2( float flDot, float flDist )
{
	return FALSE;
}

int CHeadCrab::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	if( bitsDamageType & DMG_ACID )
		flDamage = 0;

	return CBaseMonster::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
}

void CHeadCrab::Killed( entvars_t *pevAttacker, int iGib )
{
	CBaseMonster::Killed( pevAttacker, GIB_ALWAYS );
}

void CHeadCrab::IdleSound( void )
{
}

void CHeadCrab::AlertSound( void )
{
	EMIT_SOUND_DYN( edict(), CHAN_VOICE, RANDOM_SOUND_ARRAY( pAlertSounds ), GetSoundVolue(), ATTN_IDLE, 0, GetVoicePitch() );
}

void CHeadCrab::PainSound( void )
{
	EMIT_SOUND_DYN( edict(), CHAN_VOICE, RANDOM_SOUND_ARRAY( pPainSounds ), GetSoundVolue(), ATTN_IDLE, 0, GetVoicePitch() );
}

void CHeadCrab::DeathSound( void )
{
	EMIT_SOUND_DYN( edict(), CHAN_VOICE, RANDOM_SOUND_ARRAY( pDeathSounds ), GetSoundVolue(), ATTN_IDLE, 0, GetVoicePitch() );
}

Schedule_t *CHeadCrab::GetScheduleOfType( int Type )
{
	switch( Type )
	{
		case SCHED_RANGE_ATTACK1:
		{
			return &slHCRangeAttack1[0];
		}
		break;
	}

	return CBaseMonster::GetScheduleOfType( Type );
}

class CBabyCrab : public CHeadCrab
{
public:
	void Spawn( void );
	void Precache( void );
	virtual int GetVoicePitch( void ) { return PITCH_NORM + RANDOM_LONG( 40, 50 ); }
	virtual float GetSoundVolue( void ) { return 0.8f; }
};

LINK_ENTITY_TO_CLASS( monster_babycrab, CBabyCrab )

void CBabyCrab::Spawn( void )
{
	CHeadCrab::Spawn();
	SET_MODEL( ENT( pev ), "models/baby_headcrab.mdl" );
	pev->rendermode = kRenderTransTexture;
	pev->renderamt = 192;
	UTIL_SetSize( pev, Vector( -12, -12, 0 ), Vector( 12, 12, 24 ) );
	pev->health = gSkillData.headcrabHealth * 0.25f;
}

void CBabyCrab::Precache( void )
{
	PRECACHE_MODEL( "models/baby_headcrab.mdl" );
	CHeadCrab::Precache();
}
