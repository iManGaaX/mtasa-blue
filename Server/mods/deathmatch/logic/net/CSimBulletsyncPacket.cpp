/*****************************************************************************
 *
 *  PROJECT:     Multi Theft Auto
 *  LICENSE:     See LICENSE in the top level directory
 *
 *  Multi Theft Auto is available from https://www.multitheftauto.com/
 *
 *****************************************************************************/

#include "StdInc.h"
#include "SimHeaders.h"
#include "CWeaponStatManager.h"
#include "packets/CBulletsyncPacket.h"

CSimBulletsyncPacket::CSimBulletsyncPacket(ElementID id) : m_id(id)
{
    m_cache.damage.data.fValue = 0.0f;
}

bool CSimBulletsyncPacket::Read(NetBitStreamInterface& stream)
{
    std::uint8_t weaponType = 0;
    if (!stream.Read(weaponType) || !CWeaponStatManager::HasWeaponBulletSync(weaponType))
        return false;

    m_cache.weapon = static_cast<eWeaponType>(weaponType);

    if (!stream.Read(&m_cache.start) || !stream.Read(&m_cache.end))
        return false;

    const CVector vecStart(m_cache.start.data.vecPosition.fX, m_cache.start.data.vecPosition.fY, m_cache.start.data.vecPosition.fZ);
    const CVector vecEnd(m_cache.end.data.vecPosition.fX, m_cache.end.data.vecPosition.fY, m_cache.end.data.vecPosition.fZ);

    if (!vecStart.IsValid() || !vecEnd.IsValid())
        return false;

    // Huge coordinates can crash other players
    if (!vecStart.IsInWorldBounds(true) || !vecEnd.IsInWorldBounds(true))
        return false;

    if (!CBulletsyncPacket::ValidateTrajectory(vecStart, vecEnd))
        return false;

    if (stream.ReadBit())
    {
        if (!stream.Read(&m_cache.damage))
            return false;

        if (!std::isfinite(m_cache.damage.data.fValue))
            return false;

        if (m_cache.damage.data.fValue < 0.0f || m_cache.damage.data.fValue > CBulletsyncPacket::MAX_DAMAGE)
            return false;

        if (!stream.Read(m_cache.zone))
            return false;

        if (m_cache.zone > CBulletsyncPacket::MAX_BODY_ZONE)
            return false;

        if (!stream.Read(m_cache.damaged))
            return false;

        // The main path checks that a damaged target still exists. Doing that
        // here would dereference the element table from the sim thread while
        // the main thread can free entries, so the relay relies on the main
        // path check and on the receiving client ignoring unknown targets.
    }

    return true;
}

bool CSimBulletsyncPacket::Write(NetBitStreamInterface& stream) const
{
    stream.Write(m_id);
    stream.Write(static_cast<std::uint8_t>(m_cache.weapon));
    stream.Write(&m_cache.start);
    stream.Write(&m_cache.end);

    bool hasDamaged = m_cache.damage.data.fValue > 0.0f && m_cache.damaged != INVALID_ELEMENT_ID;

    stream.WriteBit(hasDamaged);
    if (hasDamaged)
    {
        stream.Write(&m_cache.damage);
        stream.Write(m_cache.zone);
        stream.Write(m_cache.damaged);
    }

    return true;
}
