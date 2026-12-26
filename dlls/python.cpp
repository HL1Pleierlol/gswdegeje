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
#include "weapons.h"
#include "monsters.h"
#include "player.h"
#include "gamerules.h"

enum python_e
{
	PYTHON_IDLE1 = 0,
	PYTHON_FIDGET,
	PYTHON_FIRE1,
	PYTHON_RELOAD,
	PYTHON_HOLSTER,
	PYTHON_DRAW,
	PYTHON_IDLE2,
	PYTHON_IDLE3
};

#if !CLIENT_DLL
class CNutProjectile : public CGrenade
{
public:
	void Spawn( void );
	void Precache( void );
	void EXPORT NutTouch( CBaseEntity *pOther );
	void EXPORT NutThink( void );
	void NutExplode( void );
	static CNutProjectile *CreateNut( Vector vecOrigin, Vector vecAngles, CBaseEntity *pOwner );

	int m_iBounces;
};

LINK_ENTITY_TO_CLASS( nut_projectile, CNutProjectile )

void CNutProjectile::Precache( void )
{
	PRECACHE_MODEL( "models/nut.mdl" );
	PRECACHE_SOUND( "weapons/nut_hit1.wav" );
	PRECACHE_SOUND( "weapons/nut_bodyhit1.wav" );
	PRECACHE_SOUND( "weapons/dynamite_extraex1.wav" );
}

void CNutProjectile::Spawn( void )
{
	Precache();
	pev->movetype = MOVETYPE_BOUNCE;
	pev->solid = SOLID_BBOX;
	pev->gravity = 0.45f;
	pev->friction = 0.9f;

	SET_MODEL( ENT( pev ), "models/nut.mdl" );
	UTIL_SetSize( pev, Vector( -2, -2, -2 ), Vector( 2, 2, 2 ) );
	UTIL_SetOrigin( pev, pev->origin );

	m_iBounces = 0;

	SetTouch( &CNutProjectile::NutTouch );
	SetThink( &CNutProjectile::NutThink );
	pev->nextthink = gpGlobals->time + 0.05f;
}

CNutProjectile *CNutProjectile::CreateNut( Vector vecOrigin, Vector vecAngles, CBaseEntity *pOwner )
{
	CNutProjectile *pNut = GetClassPtr( (CNutProjectile *)NULL );
	pNut->pev->origin = vecOrigin;
	pNut->pev->angles = vecAngles;
	pNut->Spawn();

	if( pOwner )
	{
		pNut->pev->owner = pOwner->edict();
	}

	UTIL_MakeVectors( vecAngles );
	pNut->pev->velocity = gpGlobals->v_forward * 1600.0f;
	pNut->pev->avelocity = Vector( RANDOM_FLOAT( -400, 400 ), RANDOM_FLOAT( -400, 400 ), RANDOM_FLOAT( -400, 400 ) );

	return pNut;
}

void CNutProjectile::NutThink( void )
{
	pev->velocity = pev->velocity * 0.985f;
	pev->nextthink = gpGlobals->time + 0.05f;
}

void CNutProjectile::NutExplode( void )
{
	EMIT_SOUND( ENT( pev ), CHAN_BODY, "weapons/dynamite_extraex1.wav", 1.0f, ATTN_NORM );

	TraceResult tr;
	UTIL_TraceLine( pev->origin, pev->origin + Vector( 0, 0, -16 ), ignore_monsters, ENT( pev ), &tr );

	entvars_t *pevOwner = pev->owner ? VARS( pev->owner ) : pev;

	MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, pev->origin );
		WRITE_BYTE( TE_EXPLOSION );
		WRITE_COORD( pev->origin.x );
		WRITE_COORD( pev->origin.y );
		WRITE_COORD( pev->origin.z + 10.0f );
		WRITE_SHORT( g_sModelIndexFireball );
		WRITE_BYTE( 10 );
		WRITE_BYTE( 15 );
		WRITE_BYTE( TE_EXPLFLAG_NONE );
	MESSAGE_END();

	::RadiusDamage( pev->origin, pev, pevOwner, 15.0f, 100.0f, CLASS_NONE, DMG_BLAST );

	UTIL_Remove( this );
}

void CNutProjectile::NutTouch( CBaseEntity *pOther )
{
	if( pOther->edict() == pev->owner )
		return;

	if( pOther->pev->takedamage != DAMAGE_NO && !pOther->IsBSPModel() )
	{
		EMIT_SOUND( ENT( pev ), CHAN_WEAPON, "weapons/nut_bodyhit1.wav", 1.0f, ATTN_NORM );

		float flDamage = (float)RANDOM_LONG( 35, 55 );
		if( RANDOM_LONG( 1, 100 ) <= 5 )
		{
			flDamage = 9999.0f;
		}

		entvars_t *pevOwner = pev->owner ? VARS( pev->owner ) : pev;
		Vector vecDir = pev->velocity.Normalize();

		TraceResult tr;
		UTIL_TraceLine( pev->origin - vecDir * 8.0f, pev->origin + vecDir * 16.0f, dont_ignore_monsters, ENT( pev ), &tr );

		ClearMultiDamage();
		pOther->TraceAttack( pevOwner, flDamage, vecDir, &tr, DMG_CLUB );
		ApplyMultiDamage( pev, pevOwner );

		UTIL_Remove( this );
		return;
	}

	m_iBounces++;

	if( m_iBounces >= 3 )
	{
		NutExplode();
		return;
	}

	EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, "weapons/nut_hit1.wav", 1.0f, ATTN_NORM, 0, 95 + RANDOM_LONG( 0, 10 ) );

	pev->velocity = pev->velocity * 1.25f;
	if( pev->velocity.Length() > 2400.0f )
	{
		pev->velocity = pev->velocity.Normalize() * 2400.0f;
	}
}
#endif

LINK_ENTITY_TO_CLASS( weapon_python, CPython )
LINK_ENTITY_TO_CLASS( weapon_357, CPython )

int CPython::GetItemInfo( ItemInfo *p )
{
	p->pszName = STRING( pev->classname );
	p->pszAmmo1 = "357";
	p->iMaxAmmo1 = _357_MAX_CARRY;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = PYTHON_MAX_CLIP;
	p->iFlags = 0;
	p->iSlot = 1;
	p->iPosition = 1;
	p->iId = m_iId = WEAPON_PYTHON;
	p->iWeight = PYTHON_WEIGHT;

	return 1;
}

int CPython::AddToPlayer( CBasePlayer *pPlayer )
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

void CPython::Spawn()
{
	pev->classname = MAKE_STRING( "weapon_357" );
	Precache();
	m_iId = WEAPON_PYTHON;
	SET_MODEL( ENT( pev ), "models/w_357.mdl" );

	m_iDefaultAmmo = PYTHON_DEFAULT_GIVE;

	FallInit();
}

void CPython::Precache( void )
{
	PRECACHE_MODEL( "models/v_357.mdl" );
	PRECACHE_MODEL( "models/w_357.mdl" );
	PRECACHE_MODEL( "models/p_357.mdl" );
	PRECACHE_MODEL( "models/nut.mdl" );

	PRECACHE_MODEL( "models/w_357ammobox.mdl" );
	PRECACHE_SOUND( "items/9mmclip1.wav" );

	PRECACHE_SOUND( "weapons/357_reload1.wav" );
	PRECACHE_SOUND( "weapons/357_cock1.wav" );
	PRECACHE_SOUND( "weapons/357_shot1.wav" );
	PRECACHE_SOUND( "weapons/357_shot2.wav" );

	PRECACHE_SOUND( "weapons/nut_hit1.wav" );
	PRECACHE_SOUND( "weapons/nut_bodyhit1.wav" );
	PRECACHE_SOUND( "weapons/dynamite_extraex1.wav" );

	m_usFirePython = PRECACHE_EVENT( 1, "events/python.sc" );
}

BOOL CPython::Deploy()
{
#if CLIENT_DLL
	if( bIsMultiplayer() )
#else
	if( g_pGameRules->IsMultiplayer() )
#endif
	{
		pev->body = 1;
	}
	else
	{
		pev->body = 0;
	}

	return DefaultDeploy( "models/v_357.mdl", "models/p_357.mdl", PYTHON_DRAW, "python", UseDecrement(), pev->body );
}

void CPython::Holster( int skiplocal /* = 0 */ )
{
	m_fInReload = FALSE;

	if( m_fInZoom )
	{
		SecondaryAttack();
	}

	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 1.0f;
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + UTIL_SharedRandomFloat( m_pPlayer->random_seed, 10.0f, 15.0f );
	SendWeaponAnim( PYTHON_HOLSTER );
}

void CPython::SecondaryAttack( void )
{
#if CLIENT_DLL
	if( !bIsMultiplayer() )
#else
	if( !g_pGameRules->IsMultiplayer() )
#endif
	{
		return;
	}

	if( m_pPlayer->pev->fov != 0 )
	{
		m_fInZoom = FALSE;
		m_pPlayer->pev->fov = m_pPlayer->m_iFOV = 0;
	}
	else if( m_pPlayer->pev->fov != 40 )
	{
		m_fInZoom = TRUE;
		m_pPlayer->pev->fov = m_pPlayer->m_iFOV = 40;
	}

	m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.5f;
}

void CPython::PrimaryAttack()
{
	if( m_pPlayer->pev->waterlevel == 3 )
	{
		PlayEmptySound();
		m_flNextPrimaryAttack = UTIL_WeaponTimeBase() + 0.15f;
		return;
	}

	if( m_iClip <= 0 )
	{
		if( !m_fFireOnEmpty )
			Reload();
		else
		{
			PlayEmptySound();
			m_flNextPrimaryAttack = UTIL_WeaponTimeBase() + 0.15f;
		}

		return;
	}

	m_pPlayer->m_iWeaponVolume = LOUD_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash = BRIGHT_GUN_FLASH;

	m_iClip--;

	m_pPlayer->pev->effects = (int)( m_pPlayer->pev->effects ) | EF_MUZZLEFLASH;
	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );

	UTIL_MakeVectors( m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle );

	Vector vecSrc = m_pPlayer->GetGunPosition() + gpGlobals->v_forward * 16.0f + gpGlobals->v_right * 4.0f + gpGlobals->v_up * -2.0f;
	Vector vecAngles = m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle;

#if !CLIENT_DLL
	CNutProjectile::CreateNut( vecSrc, vecAngles, m_pPlayer );
#endif

	int bUseScope = FALSE;
#if CLIENT_DLL
	bUseScope = bIsMultiplayer();
#else
	bUseScope = g_pGameRules->IsMultiplayer();
#endif
	SendWeaponAnim( PYTHON_FIRE1, UseDecrement() ? 1 : 0, bUseScope );

#if !CLIENT_DLL
	switch( RANDOM_LONG( 0, 1 ) )
	{
	case 0:
		EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/357_shot1.wav", RANDOM_FLOAT( 0.8f, 0.9f ), ATTN_NORM );
		break;
	case 1:
		EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/357_shot2.wav", RANDOM_FLOAT( 0.8f, 0.9f ), ATTN_NORM );
		break;
	}
#endif
	m_pPlayer->pev->punchangle.x -= 10.0f;

	if( !m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

	m_flNextPrimaryAttack = UTIL_WeaponTimeBase() + 0.67f;
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + UTIL_SharedRandomFloat( m_pPlayer->random_seed, 10.0f, 15.0f );
}

void CPython::Reload( void )
{
	if( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 || m_iClip == PYTHON_MAX_CLIP )
		return;

	if( m_pPlayer->pev->fov != 0 )
	{
		m_fInZoom = FALSE;
		m_pPlayer->pev->fov = m_pPlayer->m_iFOV = 0;
	}

	int bUseScope = FALSE;
#if CLIENT_DLL
	bUseScope = bIsMultiplayer();
#else
	bUseScope = g_pGameRules->IsMultiplayer();
#endif
	if( DefaultReload( PYTHON_MAX_CLIP, PYTHON_RELOAD, 1.64f, bUseScope ) )
	{
		m_flSoundDelay = 1.2f;
	}
}

void CPython::WeaponIdle( void )
{
	ResetEmptySound();

	m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );

	if( m_flSoundDelay != 0 && m_flSoundDelay <= UTIL_WeaponTimeBase() )
	{
		EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/357_reload1.wav", RANDOM_FLOAT( 0.8f, 0.9f ), ATTN_NORM );
		m_flSoundDelay = 0.0f;
	}

	if( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	int iAnim;
	float flRand = UTIL_SharedRandomFloat( m_pPlayer->random_seed, 0.0f, 1.0f );
	if( flRand <= 0.5f )
	{
		iAnim = PYTHON_IDLE1;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + ( 70.0f / 30.0f );
	}
	else if( flRand <= 0.7f )
	{
		iAnim = PYTHON_IDLE2;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + ( 60.0f / 30.0f );
	}
	else if( flRand <= 0.9f )
	{
		iAnim = PYTHON_IDLE3;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + ( 88.0f / 30.0f );
	}
	else
	{
		iAnim = PYTHON_FIDGET;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + ( 170.0f / 30.0f );
	}
	
	int bUseScope = FALSE;
#if CLIENT_DLL
	bUseScope = bIsMultiplayer();
#else
	bUseScope = g_pGameRules->IsMultiplayer();
#endif
	SendWeaponAnim( iAnim, UseDecrement() ? 1 : 0, bUseScope );
}

class CPythonAmmo : public CBasePlayerAmmo
{
	void Spawn( void )
	{ 
		Precache();
		SET_MODEL( ENT(pev), "models/w_357ammobox.mdl" );
		CBasePlayerAmmo::Spawn();
	}
	void Precache( void )
	{
		PRECACHE_MODEL( "models/w_357ammobox.mdl" );
		PRECACHE_SOUND( "items/9mmclip1.wav" );
	}
	BOOL AddAmmo( CBaseEntity *pOther )
	{ 
		if( pOther->GiveAmmo( AMMO_357BOX_GIVE, "357", _357_MAX_CARRY ) != -1 )
		{
			EMIT_SOUND( ENT( pev ), CHAN_ITEM, "items/9mmclip1.wav", 1, ATTN_NORM );
			return TRUE;
		}
		return FALSE;
	}
};

LINK_ENTITY_TO_CLASS( ammo_357, CPythonAmmo )
#endif
