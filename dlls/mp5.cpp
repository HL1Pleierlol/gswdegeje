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

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "weapons.h"
#include "nodes.h"
#include "player.h"
#include "soundent.h"
#include "gamerules.h"

enum mp5_e
{
	MP5_LONGIDLE = 0,
	MP5_IDLE1,
	MP5_RELOAD,
	MP5_DEPLOY,
	MP5_FIRE1,
	MP5_FIRE2,
	MP5_FIRE3,
	MP5_SHOOT_SCOPE,
	MP5_IDLE_SCOPE,
	MP5_START_SCOPE,
	MP5_END_SCOPE
};

LINK_ENTITY_TO_CLASS( weapon_mp5, CMP5 )
LINK_ENTITY_TO_CLASS( weapon_9mmAR, CMP5 )

int CMP5::SecondaryAmmoIndex( void )
{
	return -1;
}

void CMP5::Spawn()
{
	pev->classname = MAKE_STRING( "weapon_9mmAR" );
	Precache();
	SET_MODEL( ENT( pev ), "models/w_9mmAR.mdl" );
	m_iId = WEAPON_MP5;

	m_iDefaultAmmo = MP5_DEFAULT_GIVE;
	pev->iuser1 = 0;
	pev->fuser1 = 0.0f;

#if CLIENT_DLL
	if( bIsMultiplayer() )
#else
	if( g_pGameRules->IsMultiplayer() )
#endif
		m_iDefaultAmmo = MP5_DEFAULT_GIVE_MP;

	FallInit();
}

void CMP5::Precache( void )
{
	PRECACHE_MODEL( "models/v_9mmAR.mdl" );
	PRECACHE_MODEL( "models/w_9mmAR.mdl" );
	PRECACHE_MODEL( "models/p_9mmAR.mdl" );

	m_iShell = PRECACHE_MODEL( "models/shell.mdl" );

	PRECACHE_MODEL( "models/w_9mmARclip.mdl" );
	PRECACHE_SOUND( "items/9mmclip1.wav" );

	PRECACHE_SOUND( "items/clipinsert1.wav" );
	PRECACHE_SOUND( "items/cliprelease1.wav" );

	PRECACHE_SOUND( "weapons/hks1.wav" );
	PRECACHE_SOUND( "weapons/hks_snipe.wav" );
	PRECACHE_SOUND( "weapons/scope.wav" );
	PRECACHE_SOUND( "weapons/unscope.wav" );
	PRECACHE_SOUND( "weapons/357_cock1.wav" );

	m_usMP5 = PRECACHE_EVENT( 1, "events/mp5.sc" );
	m_usMP52 = PRECACHE_EVENT( 1, "events/mp52.sc" );
}

int CMP5::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = "9mm";
	p->iMaxAmmo1 = _9MM_MAX_CARRY;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = MP5_MAX_CLIP;
	p->iSlot = 2;
	p->iPosition = 0;
	p->iFlags = 0;
	p->iId = m_iId = WEAPON_MP5;
	p->iWeight = MP5_WEIGHT;

	return 1;
}

int CMP5::AddToPlayer( CBasePlayer *pPlayer )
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

BOOL CMP5::Deploy()
{
	pev->iuser1 = 0;
	pev->fuser1 = 0.0f;
	if( m_pPlayer )
	{
		m_pPlayer->pev->fov = m_pPlayer->m_iFOV = 0;
		m_pPlayer->pev->maxspeed = 320.0f;
	}
	return DefaultDeploy( "models/v_9mmAR.mdl", "models/p_9mmAR.mdl", MP5_DEPLOY, "mp5" );
}

void CMP5::PrimaryAttack()
{
	if( pev->iuser1 == 1 || pev->iuser1 == 3 )
		return;

	if( m_pPlayer->pev->waterlevel == 3 )
	{
		PlayEmptySound();
		m_flNextPrimaryAttack = UTIL_WeaponTimeBase() + 0.15f;
		return;
	}

	if( m_iClip <= 0 )
	{
		PlayEmptySound();
		m_flNextPrimaryAttack = UTIL_WeaponTimeBase() + 0.15f;
		return;
	}

	if( pev->iuser1 == 2 )
	{
		// Scoped heavy shot
		m_pPlayer->m_iWeaponVolume = LOUD_GUN_VOLUME;
		m_pPlayer->m_iWeaponFlash = BRIGHT_GUN_FLASH;

		m_iClip--;
		m_pPlayer->pev->effects = (int)( m_pPlayer->pev->effects ) | EF_MUZZLEFLASH;
		m_pPlayer->SetAnimation( PLAYER_ATTACK1 );
		SendWeaponAnim( MP5_SHOOT_SCOPE );

		m_pPlayer->pev->maxspeed = 110.0f;

#if !CLIENT_DLL
		EMIT_SOUND_DYN( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/hks_snipe.wav", 1.0f, ATTN_NORM, 0, 96 + RANDOM_LONG( 0, 8 ) );

		Vector vecSrc = m_pPlayer->GetGunPosition();
		Vector vecAiming = m_pPlayer->GetAutoaimVector( AUTOAIM_2DEGREES );

		TraceResult tr;
		UTIL_TraceLine( vecSrc, vecSrc + vecAiming * 8192.0f, dont_ignore_monsters, ENT( m_pPlayer->pev ), &tr );
		if( tr.flFraction < 1.0f && tr.pHit )
		{
			CBaseEntity *pHit = CBaseEntity::Instance( tr.pHit );
			if( pHit )
			{
				ClearMultiDamage();
				pHit->TraceAttack( m_pPlayer->pev, gSkillData.plrDmgGauss, vecAiming, &tr, DMG_BULLET | DMG_ENERGYBEAM );
				ApplyMultiDamage( m_pPlayer->pev, m_pPlayer->pev );
			}
			DecalGunshot( &tr, BULLET_PLAYER_MP5 );
		}
#endif

		m_pPlayer->pev->punchangle.x -= 5.0f;

		if( !m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
			m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

		m_flNextPrimaryAttack = GetNextAttackDelay( 1.1f );
		m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 1.1f;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 1.1f;
	}
	else
	{
		// Normal hipfire (improved accuracy)
		m_pPlayer->m_iWeaponVolume = NORMAL_GUN_VOLUME;
		m_pPlayer->m_iWeaponFlash = NORMAL_GUN_FLASH;

		m_iClip--;
		m_pPlayer->pev->effects = (int)( m_pPlayer->pev->effects ) | EF_MUZZLEFLASH;
		m_pPlayer->SetAnimation( PLAYER_ATTACK1 );

		switch( RANDOM_LONG( 0, 2 ) )
		{
		case 0: SendWeaponAnim( MP5_FIRE1 ); break;
		case 1: SendWeaponAnim( MP5_FIRE2 ); break;
		case 2: SendWeaponAnim( MP5_FIRE3 ); break;
		}

#if !CLIENT_DLL
		EMIT_SOUND_DYN( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/hks1.wav", 1.0f, ATTN_NORM, 0, 96 + RANDOM_LONG( 0, 8 ) );

		Vector vecSrc = m_pPlayer->GetGunPosition();
		Vector vecAiming = m_pPlayer->GetAutoaimVector( AUTOAIM_5DEGREES );
		m_pPlayer->FireBullets( 1, vecSrc, vecAiming, VECTOR_CONE_2DEGREES, 8192, BULLET_PLAYER_MP5, 2, 0, m_pPlayer->pev );
#endif

		m_pPlayer->pev->punchangle.x -= 0.8f;

		if( !m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
			m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

		m_flNextPrimaryAttack = GetNextAttackDelay( 0.1f );
		if( m_flNextPrimaryAttack < UTIL_WeaponTimeBase() )
			m_flNextPrimaryAttack = UTIL_WeaponTimeBase() + 0.1f;

		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + UTIL_SharedRandomFloat( m_pPlayer->random_seed, 10, 15 );
	}
}

void CMP5::SecondaryAttack( void )
{
	if( pev->iuser1 == 1 || pev->iuser1 == 3 )
		return;

	if( pev->iuser1 == 0 )
	{
		// Start scoping
		pev->iuser1 = 1;
		pev->fuser1 = gpGlobals->time + 0.44f;
		SendWeaponAnim( MP5_START_SCOPE );

		m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.44f;
		m_flNextPrimaryAttack = GetNextAttackDelay( 0.44f );
		m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.44f;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 0.44f;
	}
	else if( pev->iuser1 == 2 )
	{
		// Start unscoping
		pev->iuser1 = 3;
		pev->fuser1 = gpGlobals->time + 0.44f;
		SendWeaponAnim( MP5_END_SCOPE );

		m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.44f;
		m_flNextPrimaryAttack = GetNextAttackDelay( 0.44f );
		m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.44f;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 0.44f;
	}
}

void CMP5::Reload( void )
{
	if( pev->iuser1 == 1 || pev->iuser1 == 3 )
		return;

	if( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 || m_iClip == MP5_MAX_CLIP )
		return;

	if( pev->iuser1 == 2 )
	{
		pev->iuser1 = 0;
		m_pPlayer->pev->fov = m_pPlayer->m_iFOV = 0;
		m_pPlayer->pev->maxspeed = 320.0f;
#if !CLIENT_DLL
		EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_ITEM, "weapons/unscope.wav", 1.0f, ATTN_NORM );
#endif
	}

	DefaultReload( MP5_MAX_CLIP, MP5_RELOAD, 1.74f );
}

void CMP5::WeaponIdle( void )
{
	if( pev->iuser1 == 1 && gpGlobals->time >= pev->fuser1 )
	{
		pev->iuser1 = 2;
		m_pPlayer->pev->fov = m_pPlayer->m_iFOV = 45;
		m_pPlayer->pev->maxspeed = 160.0f;
#if !CLIENT_DLL
		EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_ITEM, "weapons/scope.wav", 1.0f, ATTN_NORM );
#endif
		SendWeaponAnim( MP5_IDLE_SCOPE );
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 5.0f;
		return;
	}

	if( pev->iuser1 == 3 && gpGlobals->time >= pev->fuser1 )
	{
		pev->iuser1 = 0;
		m_pPlayer->pev->fov = m_pPlayer->m_iFOV = 0;
		m_pPlayer->pev->maxspeed = 320.0f;
#if !CLIENT_DLL
		EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_ITEM, "weapons/unscope.wav", 1.0f, ATTN_NORM );
#endif
		SendWeaponAnim( MP5_IDLE1 );
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 5.0f;
		return;
	}

	if( pev->iuser1 == 1 || pev->iuser1 == 3 )
		return;

	ResetEmptySound();

	m_pPlayer->GetAutoaimVector( AUTOAIM_5DEGREES );

	if( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	if( pev->iuser1 == 2 )
	{
		m_pPlayer->pev->maxspeed = 160.0f;
		SendWeaponAnim( MP5_IDLE_SCOPE );
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 5.0f;
		return;
	}

	int iAnim;
	switch( RANDOM_LONG( 0, 1 ) )
	{
	case 0:	
		iAnim = MP5_LONGIDLE;	
		break;
	default:
	case 1:
		iAnim = MP5_IDLE1;
		break;
	}

	SendWeaponAnim( iAnim );

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + UTIL_SharedRandomFloat( m_pPlayer->random_seed, 10, 15 );
}

class CMP5AmmoClip : public CBasePlayerAmmo
{
	void Spawn( void )
	{
		Precache();
		SET_MODEL( ENT( pev ), "models/w_9mmARclip.mdl" );
		CBasePlayerAmmo::Spawn();
	}
	void Precache( void )
	{
		PRECACHE_MODEL( "models/w_9mmARclip.mdl" );
		PRECACHE_SOUND( "items/9mmclip1.wav" );
	}
	BOOL AddAmmo( CBaseEntity *pOther ) 
	{ 
		int bResult = ( pOther->GiveAmmo( AMMO_MP5CLIP_GIVE, "9mm", _9MM_MAX_CARRY ) != -1 );
		if( bResult )
		{
			EMIT_SOUND( ENT( pev ), CHAN_ITEM, "items/9mmclip1.wav", 1, ATTN_NORM );
		}
		return bResult;
	}
};

LINK_ENTITY_TO_CLASS( ammo_mp5clip, CMP5AmmoClip )
LINK_ENTITY_TO_CLASS( ammo_9mmAR, CMP5AmmoClip )

class CMP5Chainammo : public CBasePlayerAmmo
{
	void Spawn( void )
	{ 
		Precache();
		SET_MODEL( ENT( pev ), "models/w_chainammo.mdl" );
		CBasePlayerAmmo::Spawn();
	}
	void Precache( void )
	{
		PRECACHE_MODEL( "models/w_chainammo.mdl" );
		PRECACHE_SOUND( "items/9mmclip1.wav" );
	}
	BOOL AddAmmo( CBaseEntity *pOther ) 
	{ 
		int bResult = ( pOther->GiveAmmo( AMMO_CHAINBOX_GIVE, "9mm", _9MM_MAX_CARRY ) != -1 );
		if( bResult )
		{
			EMIT_SOUND( ENT( pev ), CHAN_ITEM, "items/9mmclip1.wav", 1, ATTN_NORM );
		}
		return bResult;
	}
};

LINK_ENTITY_TO_CLASS( ammo_9mmbox, CMP5Chainammo )

class CMP5AmmoGrenade : public CBasePlayerAmmo
{
	void Spawn( void )
	{
		Precache();
		SET_MODEL( ENT( pev ), "models/w_ARgrenade.mdl" );
		CBasePlayerAmmo::Spawn();
	}
	void Precache( void )
	{
		PRECACHE_MODEL( "models/w_ARgrenade.mdl" );
		PRECACHE_SOUND( "items/9mmclip1.wav" );
	}
	BOOL AddAmmo( CBaseEntity *pOther ) 
	{ 
		int bResult = ( pOther->GiveAmmo( AMMO_M203BOX_GIVE, "ARgrenades", M203_GRENADE_MAX_CARRY ) != -1 );

		if( bResult )
		{
			EMIT_SOUND( ENT( pev ), CHAN_ITEM, "items/9mmclip1.wav", 1, ATTN_NORM );
		}
		return bResult;
	}
};

LINK_ENTITY_TO_CLASS( ammo_mp5grenades, CMP5AmmoGrenade )
LINK_ENTITY_TO_CLASS( ammo_ARgrenades, CMP5AmmoGrenade )
