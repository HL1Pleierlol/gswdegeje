/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   Use, distribution, and modification of this source code and/or resulting
*   object code is restricted to non-commercial enhancements to products from
*   Valve LLC.  All other use, distribution, or modification is prohibited
*   without written permission from Valve LLC.
*
****/
#if !OEM_BUILD && !HLDEMO_BUILD

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "weapons.h"
#include "nodes.h"
#include "player.h"
#include "gamerules.h"

#if !CLIENT_DLL
class CCannonBall : public CGrenade
{
public:
	void Spawn( void );
	void Precache( void );
	void EXPORT BallTouch( CBaseEntity *pOther );
	void EXPORT BallThink( void );
	void ExplodeBall( float flDamage, float flRadius, float flShakeAmp );
	static CCannonBall *CreateBall( Vector vecOrigin, Vector vecAngles, CBaseEntity *pOwner, BOOL bAltFire );

	BOOL m_bAltFire;
	float m_flSpawnTime;
	float m_flExplodeTime;
	float m_flNextHitSound;
};

LINK_ENTITY_TO_CLASS( cannon_ball, CCannonBall )

void CCannonBall::Precache( void )
{
	PRECACHE_MODEL( "models/w_crossbow_clip.mdl" );
	PRECACHE_SOUND( "weapons/cannonball_bodyhit1.wav" );
	PRECACHE_SOUND( "weapons/cannonball_hit1.wav" );
}

void CCannonBall::Spawn( void )
{
	Precache();
	pev->movetype = MOVETYPE_BOUNCE;
	pev->solid = SOLID_BBOX;
	pev->gravity = 0.05f;
	pev->friction = 0.8f;

	SET_MODEL( ENT( pev ), "models/w_crossbow_clip.mdl" );
	UTIL_SetSize( pev, Vector( -10, -10, -10 ), Vector( 10, 10, 10 ) );
	UTIL_SetOrigin( pev, pev->origin );

	m_flSpawnTime = gpGlobals->time;
	m_flExplodeTime = gpGlobals->time + 3.0f;
	m_flNextHitSound = 0.0f;

	SetTouch( &CCannonBall::BallTouch );
	SetThink( &CCannonBall::BallThink );
	pev->nextthink = gpGlobals->time + 0.05f;
}

CCannonBall *CCannonBall::CreateBall( Vector vecOrigin, Vector vecAngles, CBaseEntity *pOwner, BOOL bAltFire )
{
	CCannonBall *pBall = GetClassPtr( (CCannonBall *)NULL );
	pBall->pev->origin = vecOrigin;
	pBall->pev->angles = vecAngles;
	pBall->m_bAltFire = bAltFire;
	pBall->Spawn();

	if( pOwner )
	{
		pBall->pev->owner = pOwner->edict();
	}

	UTIL_MakeVectors( vecAngles );

	if( bAltFire )
	{
		Vector vecDir = gpGlobals->v_forward + gpGlobals->v_right * RANDOM_FLOAT( -0.06f, 0.06f ) + gpGlobals->v_up * RANDOM_FLOAT( -0.06f, 0.06f );
		pBall->pev->velocity = vecDir.Normalize() * 1400.0f;
		pBall->pev->gravity = 0.35f;
	}
	else
	{
		pBall->pev->velocity = gpGlobals->v_forward * 1800.0f;
		pBall->pev->gravity = 0.02f;
	}

	pBall->pev->avelocity = Vector( RANDOM_FLOAT( -250, 250 ), RANDOM_FLOAT( -250, 250 ), RANDOM_FLOAT( -250, 250 ) );

	return pBall;
}

void CCannonBall::ExplodeBall( float flDamage, float flRadius, float flShakeAmp )
{
	UTIL_ScreenShake( pev->origin, flShakeAmp, 150.0f, 0.7f, flRadius * 2.5f );

	int iContents = UTIL_PointContents( pev->origin );
	int iScale = ( flDamage > 120.0f ) ? 28 : 18;

	MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, pev->origin );
		WRITE_BYTE( TE_EXPLOSION );
		WRITE_COORD( pev->origin.x );
		WRITE_COORD( pev->origin.y );
		WRITE_COORD( pev->origin.z + 12.0f );
		if( iContents != CONTENTS_WATER )
			WRITE_SHORT( g_sModelIndexFireball );
		else
			WRITE_SHORT( g_sModelIndexWExplosion );
		WRITE_BYTE( iScale );
		WRITE_BYTE( 15 );
		WRITE_BYTE( TE_EXPLFLAG_NONE );
	MESSAGE_END();

	entvars_t *pevOwner = pev->owner ? VARS( pev->owner ) : pev;
	::RadiusDamage( pev->origin, pev, pevOwner, flDamage, flRadius, CLASS_NONE, DMG_BLAST | DMG_ALWAYSGIB );

	UTIL_Remove( this );
}

void CCannonBall::BallThink( void )
{
	if( !m_bAltFire )
	{
		if( gpGlobals->time >= m_flExplodeTime )
		{
			ExplodeBall( 105.0f, 180.0f, 8.0f );
			return;
		}

		if( gpGlobals->time - m_flSpawnTime > 0.45f )
		{
			pev->gravity = 0.75f;
		}

		float flSpeed = pev->velocity.Length();
		if( flSpeed < 100.0f )
		{
			pev->avelocity = g_vecZero;
			if( pev->flags & FL_ONGROUND )
			{
				pev->velocity = g_vecZero;
			}
		}
		else
		{
			pev->avelocity = pev->avelocity * 0.92f;
		}
	}

	pev->nextthink = gpGlobals->time + 0.05f;
}

void CCannonBall::BallTouch( CBaseEntity *pOther )
{
	if( pOther->edict() == pev->owner && ( gpGlobals->time - m_flSpawnTime ) < 0.25f )
		return;

	if( m_bAltFire )
	{
		ExplodeBall( 220.0f, 280.0f, 16.0f );
		return;
	}

	float flSpeed = pev->velocity.Length();

	if( pOther->pev->takedamage != DAMAGE_NO && !pOther->IsBSPModel() )
	{
		if( flSpeed > 180.0f )
		{
			EMIT_SOUND( ENT( pev ), CHAN_BODY, "weapons/cannonball_bodyhit1.wav", 1.0f, ATTN_NORM );

			entvars_t *pevOwner = pev->owner ? VARS( pev->owner ) : pev;
			Vector vecDir = pev->velocity.Normalize();

			TraceResult tr;
			UTIL_TraceLine( pev->origin - vecDir * 12.0f, pev->origin + vecDir * 24.0f, dont_ignore_monsters, ENT( pev ), &tr );

			ClearMultiDamage();
			pOther->TraceAttack( pevOwner, 9999.0f, vecDir, &tr, DMG_CRUSH | DMG_ALWAYSGIB );
			ApplyMultiDamage( pev, pevOwner );

			pev->velocity = pev->velocity * 0.85f;
		}
		return;
	}

	if( flSpeed > 160.0f && gpGlobals->time >= m_flNextHitSound )
	{
		m_flNextHitSound = gpGlobals->time + 0.22f;

		EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, "weapons/cannonball_hit1.wav", 1.0f, ATTN_NORM, 0, 95 + RANDOM_LONG( 0, 10 ) );
		UTIL_ScreenShake( pev->origin, 4.0f, 120.0f, 0.3f, 250.0f );

		pev->velocity = pev->velocity * 0.8f;

		CBaseEntity *pOwnerEnt = pev->owner ? CBaseEntity::Instance( pev->owner ) : NULL;
		CBaseEntity *pScan = NULL;
		CBaseEntity *pBestTarget = NULL;
		float flBestDist = 600.0f;

		while( ( pScan = UTIL_FindEntityInSphere( pScan, pev->origin, flBestDist ) ) != NULL )
		{
			if( pScan->edict() == pev->owner || !pScan->IsAlive() || !( pScan->pev->flags & FL_MONSTER ) )
				continue;

			if( pOwnerEnt )
			{
				CBaseMonster *pMonster = pScan->MyMonsterPointer();
				if( !pMonster || pMonster->IRelationship( pOwnerEnt ) <= R_NO )
					continue;
			}

			float flDist = ( pScan->Center() - pev->origin ).Length();
			if( flDist < flBestDist )
			{
				flBestDist = flDist;
				pBestTarget = pScan;
			}
		}

		if( pBestTarget )
		{
			Vector vecToEnemy = ( pBestTarget->Center() - pev->origin ).Normalize();
			Vector vecHorizDir = Vector( vecToEnemy.x, vecToEnemy.y, 0.0f ).Normalize();
			float flHorizSpeed = Vector( pev->velocity.x, pev->velocity.y, 0.0f ).Length();
			if( flHorizSpeed < 300.0f )
				flHorizSpeed = 300.0f;

			pev->velocity.x = vecHorizDir.x * flHorizSpeed;
			pev->velocity.y = vecHorizDir.y * flHorizSpeed;
		}
		else
		{
			Vector vecRand = Vector( RANDOM_FLOAT( -1.0f, 1.0f ), RANDOM_FLOAT( -1.0f, 1.0f ), 0.0f ).Normalize();
			float flHorizSpeed = Vector( pev->velocity.x, pev->velocity.y, 0.0f ).Length();
			pev->velocity.x = ( pev->velocity.x * 0.5f ) + ( vecRand.x * flHorizSpeed * 0.5f );
			pev->velocity.y = ( pev->velocity.y * 0.5f ) + ( vecRand.y * flHorizSpeed * 0.5f );
		}
	}
}
#endif

enum crossbow_e
{
	CROSSBOW_IDLE1 = 0,
	CROSSBOW_FIDGET1,
	CROSSBOW_FIDGET2,
	CROSSBOW_FIRE1,
	CROSSBOW_FIRE_ALT,
	CROSSBOW_DRAW1,
	CROSSBOW_HOLSTER1
};

LINK_ENTITY_TO_CLASS( weapon_crossbow, CCrossbow )

void CCrossbow::Spawn()
{
	Precache();
	m_iId = WEAPON_CROSSBOW;
	SET_MODEL( ENT( pev ), "models/w_crossbow.mdl" );

	m_iDefaultAmmo = CROSSBOW_DEFAULT_GIVE;

	FallInit();
}

int CCrossbow::AddToPlayer( CBasePlayer *pPlayer )
{
	if( CBasePlayerWeapon::AddToPlayer( pPlayer ) )
	{
		MESSAGE_BEGIN( MSG_ONE, gmsgWeapPickup, NULL, pPlayer->pev );
			WRITE_BYTE( m_iId );
		MESSAGE_END();
		return TRUE;
	}
	return FALSE;
}

void CCrossbow::Precache( void )
{
	PRECACHE_MODEL( "models/w_crossbow.mdl" );
	PRECACHE_MODEL( "models/v_crossbow.mdl" );
	PRECACHE_MODEL( "models/p_crossbow.mdl" );
	PRECACHE_MODEL( "models/w_crossbow_clip.mdl" );

	PRECACHE_SOUND( "weapons/cannon_fire1.wav" );
	PRECACHE_SOUND( "weapons/cannon_firealt1.wav" );
	PRECACHE_SOUND( "weapons/cannon_noammo.wav" );
	PRECACHE_SOUND( "weapons/cannonball_bodyhit1.wav" );
	PRECACHE_SOUND( "weapons/cannonball_hit1.wav" );

	UTIL_PrecacheOther( "cannon_ball" );
}

int CCrossbow::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = "bolts";
	p->iMaxAmmo1 = BOLT_MAX_CARRY;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = WEAPON_NOCLIP;
	p->iSlot = 2;
	p->iPosition = 2;
	p->iId = WEAPON_CROSSBOW;
	p->iFlags = 0;
	p->iWeight = CROSSBOW_WEIGHT;
	return 1;
}

BOOL CCrossbow::Deploy()
{
	return DefaultDeploy( "models/v_crossbow.mdl", "models/p_crossbow.mdl", CROSSBOW_DRAW1, "bow" );
}

void CCrossbow::Holster( int skiplocal /* = 0 */ )
{
	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.5f;
	SendWeaponAnim( CROSSBOW_HOLSTER1 );
}

void CCrossbow::PrimaryAttack( void )
{
	if( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
	{
#if !CLIENT_DLL
		EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/cannon_noammo.wav", 1.0f, ATTN_NORM );
#endif
		m_flNextPrimaryAttack = GetNextAttackDelay( 0.5f );
		m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.5f;
		return;
	}

	m_pPlayer->m_iWeaponVolume = LOUD_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash = BRIGHT_GUN_FLASH;

	m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType]--;
	m_pPlayer->pev->effects = (int)( m_pPlayer->pev->effects ) | EF_MUZZLEFLASH;
	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );
	SendWeaponAnim( CROSSBOW_FIRE1 );

	UTIL_MakeVectors( m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle );
	Vector vecSrc = m_pPlayer->GetGunPosition() + gpGlobals->v_forward * 24.0f + gpGlobals->v_up * -4.0f;
	Vector vecAngles = m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle;

#if !CLIENT_DLL
	EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/cannon_fire1.wav", 1.0f, ATTN_NORM );
	UTIL_ScreenShake( m_pPlayer->pev->origin, 5.0f, 150.0f, 0.35f, 256.0f );
	CCannonBall::CreateBall( vecSrc, vecAngles, m_pPlayer, FALSE );
#endif

	m_pPlayer->pev->punchangle.x -= 4.0f;

	if( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

	m_flNextPrimaryAttack = GetNextAttackDelay( 0.83f );
	m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.83f;
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 5.0f;
}

void CCrossbow::SecondaryAttack( void )
{
	if( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
	{
#if !CLIENT_DLL
		EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/cannon_noammo.wav", 1.0f, ATTN_NORM );
#endif
		m_flNextPrimaryAttack = GetNextAttackDelay( 0.5f );
		m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.5f;
		return;
	}

	m_pPlayer->m_iWeaponVolume = LOUD_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash = BRIGHT_GUN_FLASH;

	m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType]--;
	m_pPlayer->pev->effects = (int)( m_pPlayer->pev->effects ) | EF_MUZZLEFLASH;
	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );
	SendWeaponAnim( CROSSBOW_FIRE_ALT );

	UTIL_MakeVectors( m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle );
	Vector vecSrc = m_pPlayer->GetGunPosition() + gpGlobals->v_forward * 24.0f + gpGlobals->v_up * -4.0f;
	Vector vecAngles = m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle;

#if !CLIENT_DLL
	EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/cannon_firealt1.wav", 1.0f, ATTN_NORM );
	UTIL_ScreenShake( m_pPlayer->pev->origin, 10.0f, 180.0f, 0.5f, 300.0f );
	CCannonBall::CreateBall( vecSrc, vecAngles, m_pPlayer, TRUE );
#endif

	m_pPlayer->pev->punchangle.x -= 8.0f;

	if( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

	m_flNextPrimaryAttack = GetNextAttackDelay( 1.67f );
	m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 1.67f;
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 5.0f;
}

void CCrossbow::Reload( void )
{
}

void CCrossbow::WeaponIdle( void )
{
	m_pPlayer->GetAutoaimVector( AUTOAIM_2DEGREES );

	ResetEmptySound();
	
	if( m_flTimeWeaponIdle < UTIL_WeaponTimeBase() )
	{
		float flRand = UTIL_SharedRandomFloat( m_pPlayer->random_seed, 0, 1 );
		if( flRand <= 0.75f )
		{
			SendWeaponAnim( CROSSBOW_IDLE1 );
			m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + UTIL_SharedRandomFloat( m_pPlayer->random_seed, 10, 15 );
		}
		else if( flRand <= 0.88f )
		{
			SendWeaponAnim( CROSSBOW_FIDGET1 );
			m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + ( 90.0f / 30.0f );
		}
		else
		{
			SendWeaponAnim( CROSSBOW_FIDGET2 );
			m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + ( 80.0f / 30.0f );
		}
	}
}

class CCrossbowAmmo : public CBasePlayerAmmo
{
	void Spawn( void )
	{ 
		Precache();
		SET_MODEL( ENT( pev ), "models/w_crossbow_clip.mdl" );
		CBasePlayerAmmo::Spawn();
	}
	void Precache( void )
	{
		PRECACHE_MODEL( "models/w_crossbow_clip.mdl" );
		PRECACHE_SOUND( "items/9mmclip1.wav" );
	}
	BOOL AddAmmo( CBaseEntity *pOther )
	{ 
		if( pOther->GiveAmmo( AMMO_CROSSBOWCLIP_GIVE, "bolts", BOLT_MAX_CARRY ) != -1 )
		{
			EMIT_SOUND( ENT( pev ), CHAN_ITEM, "items/9mmclip1.wav", 1, ATTN_NORM );
			return TRUE;
		}
		return FALSE;
	}
};

LINK_ENTITY_TO_CLASS( ammo_crossbow, CCrossbowAmmo )
#endif
