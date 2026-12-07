/*
  LibISDB
  Copyright(c) 2017-2020 DBCTRADO

  This program is free software; you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation; either version 2 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program; if not, write to the Free Software
  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
*/

/**
 @file   CaptionFilter.cpp
 @brief  字幕フィルタ
 @author DBCTRADO
*/


#include "../LibISDBPrivate.hpp"
#include "CaptionFilter.hpp"
#include "../TS/Tables.hpp"
#include "../TS/PSISection.hpp"
#include "../Utilities/Utilities.hpp"
#include <functional>
#include <map>
#include "../Base/DebugDef.hpp"


namespace LibISDB
{


namespace
{


class CaptionStream : public PIDMapTarget
{
// PIDMapTarget
	bool StorePacket(const TSPacket *pPacket) override
	{
		m_CaptionParser.StorePacket(pPacket);
		return false;
	}

	void OnPIDUnmapped(uint16_t PID) override
	{
		delete this;
	}

	CaptionParser m_CaptionParser;

public:
	CaptionStream(bool OneSeg)
		: m_CaptionParser(OneSeg)
	{
	}

	void SetCaptionHandler(CaptionParser::CaptionHandler *pHandler)
	{
		m_CaptionParser.SetCaptionHandler(pHandler);
	}

	void SetDRCSMap(CaptionParser::DRCSMap *pDRCSMap)
	{
		m_CaptionParser.SetDRCSMap(pDRCSMap);
	}

	CaptionParser * GetParser() { return &m_CaptionParser; }
};


// dantto4k が 4K/8K 放送の字幕を ARIB-TTML のまま載せる ES の format_identifier
constexpr uint32_t FORMAT_IDENTIFIER_D4KA = 0x44344B41_u32;
// その ES で字幕を運ぶセクションの table_id
constexpr uint8_t TABLE_ID_TTML_CAPTION = 0xC1_u8;
// 組み立て中に保持する文書の最大数
constexpr size_t MAX_PENDING_TTML_DOCUMENTS = 16;


class TTMLCaptionStream
	: public PIDMapTarget
	, protected PSISectionParser::PSISectionHandler
{
public:
	typedef std::function<void(const uint8_t *pData, size_t DataSize)> DataHandler;

	TTMLCaptionStream()
		: m_SectionParser(this)
	{
	}

	void SetDataHandler(DataHandler Handler)
	{
		m_DataHandler = std::move(Handler);
		m_PendingList.clear();
	}

private:
// PIDMapTarget
	bool StorePacket(const TSPacket *pPacket) override
	{
		if (m_DataHandler)
			m_SectionParser.StorePacket(pPacket);
		return false;
	}

	void OnPIDUnmapped(uint16_t PID) override
	{
		delete this;
	}

// PSISectionParser::PSISectionHandler
	bool OnPSISection(const PSISectionParser *pParser, const PSISection *pSection) override
	{
		if (pSection->GetTableID() != TABLE_ID_TTML_CAPTION || !m_DataHandler)
			return true;

		// table_id_extension は送信通番で、大きいものは section_number で分割されている
		const uint16_t Sequence = pSection->GetTableIDExtension();
		const uint8_t LastSectionNumber = pSection->GetLastSectionNumber();
		auto it = m_PendingList.find(Sequence);
		if (it == m_PendingList.end()) {
			if (m_PendingList.size() >= MAX_PENDING_TTML_DOCUMENTS)
				m_PendingList.erase(m_PendingList.begin());
			it = m_PendingList.emplace(Sequence, PendingDocument()).first;
			it->second.LastSectionNumber = LastSectionNumber;
		} else if (it->second.LastSectionNumber != LastSectionNumber) {
			it->second.LastSectionNumber = LastSectionNumber;
			it->second.Parts.clear();
		}

		const uint8_t *pPayload = pSection->GetPayloadData();
		const uint16_t PayloadSize = pSection->GetPayloadSize();
		it->second.Parts[pSection->GetSectionNumber()].assign(pPayload, pPayload + PayloadSize);
		if (it->second.Parts.size() != static_cast<size_t>(LastSectionNumber) + 1)
			return true;

		std::vector<uint8_t> Data;
		for (auto const &e : it->second.Parts)
			Data.insert(Data.end(), e.second.begin(), e.second.end());
		m_PendingList.erase(it);

		m_DataHandler(Data.data(), Data.size());

		return true;
	}

	struct PendingDocument {
		uint8_t LastSectionNumber = 0;
		std::map<uint8_t, std::vector<uint8_t>> Parts;
	};

	PSISectionParser m_SectionParser;
	DataHandler m_DataHandler;
	std::map<uint16_t, PendingDocument> m_PendingList;
};


}




CaptionFilter::CaptionFilter()
	: m_FollowActiveService(true)
	, m_TargetServiceID(SERVICE_ID_INVALID)
	, m_TargetComponentTag(0xFF)
	, m_TargetESPID(PID_INVALID)
	, m_TargetTTMLESPID(PID_INVALID)

	, m_pCaptionHandler(nullptr)
	, m_pDRCSMap(nullptr)
{
	Reset();
}


void CaptionFilter::Reset()
{
	BlockLock Lock(m_FilterLock);

	m_ServiceList.clear();

	m_TargetESPID = PID_INVALID;
	m_TargetTTMLESPID = PID_INVALID;

	m_PIDMapManager.UnmapAllTargets();

	m_PIDMapManager.MapTarget(
		PID_PAT, PSITableBase::CreateWithHandler<PATTable>(&CaptionFilter::OnPATSection, this));
}


void CaptionFilter::SetActiveServiceID(uint16_t ServiceID)
{
	if (m_FollowActiveService)
		SetTargetStream(ServiceID);
}


bool CaptionFilter::ProcessData(DataStream *pData)
{
	if (pData->Is<TSPacket>())
		m_PIDMapManager.StorePacketStream(pData);

	return true;
}


bool CaptionFilter::SetTargetStream(uint16_t ServiceID, uint8_t ComponentTag)
{
	BlockLock Lock(m_FilterLock);

	LIBISDB_TRACE(LIBISDB_STR("Select caption : service_id {:04X} / component_tag {:02X}\n"), ServiceID, ComponentTag);

	if (m_TargetESPID != PID_INVALID) {
		CaptionStream *pStream = m_PIDMapManager.GetMapTarget<CaptionStream>(m_TargetESPID);

		if (pStream != nullptr) {
			pStream->SetCaptionHandler(nullptr);
			pStream->SetDRCSMap(nullptr);
		}

		m_TargetESPID = PID_INVALID;
	}

	if (m_TargetTTMLESPID != PID_INVALID) {
		TTMLCaptionStream *pStream = m_PIDMapManager.GetMapTarget<TTMLCaptionStream>(m_TargetTTMLESPID);

		if (pStream != nullptr)
			pStream->SetDataHandler(nullptr);

		m_TargetTTMLESPID = PID_INVALID;
	}

	const int Index = GetServiceIndexByID(ServiceID);
	if (Index >= 0) {
		const uint16_t TTMLESPID = m_ServiceList[Index].TTMLESPID;

		if (TTMLESPID != PID_INVALID) {
			TTMLCaptionStream *pStream = m_PIDMapManager.GetMapTarget<TTMLCaptionStream>(TTMLESPID);

			if (pStream != nullptr) {
				pStream->SetDataHandler(
					[this](const uint8_t *pData, size_t DataSize) { OnTTMLCaptionData(pData, DataSize); });
				m_TargetTTMLESPID = TTMLESPID;
			}
		}

		uint16_t TargetESPID = PID_INVALID;

		if (ComponentTag == 0xFF) {
			if (!m_ServiceList[Index].CaptionESList.empty())
				TargetESPID = m_ServiceList[Index].CaptionESList[0].PID;
		} else {
			for (auto const &e : m_ServiceList[Index].CaptionESList) {
				if (e.ComponentTag == ComponentTag) {
					TargetESPID = e.PID;
					break;
				}
			}
		}

		if (TargetESPID != PID_INVALID) {
			CaptionStream *pStream = m_PIDMapManager.GetMapTarget<CaptionStream>(TargetESPID);

			if (pStream != nullptr) {
				pStream->SetCaptionHandler(this);
				pStream->SetDRCSMap(m_pDRCSMap);
				m_TargetESPID = TargetESPID;
			}
		}
	}

	m_TargetServiceID = ServiceID;
	m_TargetComponentTag = ComponentTag;

	return true;
}


void CaptionFilter::SetFollowActiveService(bool Follow)
{
	BlockLock Lock(m_FilterLock);

	m_FollowActiveService = Follow;
}


void CaptionFilter::SetCaptionHandler(Handler *pHandler)
{
	BlockLock Lock(m_FilterLock);

	m_pCaptionHandler = pHandler;
}


void CaptionFilter::SetDRCSMap(DRCSMap *pDRCSMap)
{
	BlockLock Lock(m_FilterLock);

	m_pDRCSMap = pDRCSMap;

	CaptionParser *pParser = GetCurrentCaptionParser();
	if (pParser != nullptr)
		pParser->SetDRCSMap(pDRCSMap);
}


int CaptionFilter::GetLanguageCount() const
{
	BlockLock Lock(m_FilterLock);

	const CaptionParser *pParser = GetCurrentCaptionParser();
	if (pParser == nullptr)
		return 0;

	return pParser->GetLanguageCount();
}


uint32_t CaptionFilter::GetLanguageCode(uint8_t LanguageTag) const
{
	BlockLock Lock(m_FilterLock);

	const CaptionParser *pParser = GetCurrentCaptionParser();
	if (pParser == nullptr)
		return 0;

	return pParser->GetLanguageCodeByTag(LanguageTag);
}


bool CaptionFilter::HasTTMLCaptionStream() const
{
	BlockLock Lock(m_FilterLock);

	return m_TargetTTMLESPID != PID_INVALID;
}


void CaptionFilter::OnLanguageUpdate(CaptionParser *pParser)
{
	if (m_pCaptionHandler != nullptr)
		m_pCaptionHandler->OnLanguageUpdate(this, pParser);
}


void CaptionFilter::OnCaption(
	CaptionParser *pParser, uint8_t Language, const CharType *pText,
	const ARIBStringDecoder::FormatList *pFormatList)
{
	if (m_pCaptionHandler != nullptr)
		m_pCaptionHandler->OnCaption(this, pParser, Language, pText, pFormatList);
}


void CaptionFilter::OnTTMLCaptionData(const uint8_t *pData, size_t DataSize)
{
	/*
		component_tag                 16
		data_type                      8
		tmd                            8
		pts_flag                       8  0x80: pts が有効
		reserved                       7
		pts                           33
		data_size                     32
		extension_length               8
		-- 拡張部分 --
		ISO_639_language_code         24
		resolution                     8
		(以下略)
		-- ここまで --
		data_byte                      N
	*/
	if (DataSize < 15)
		return;

	const size_t ExtensionLength = pData[14];
	const size_t HeaderSize = 15 + ExtensionLength;
	if (DataSize < HeaderSize || Load32(&pData[10]) != DataSize - HeaderSize)
		return;

	TTMLCaptionInfo Info;
	Info.ComponentTag = pData[1];
	Info.DataType = pData[2];
	Info.TMD = pData[3] & 0x0F;
	Info.PTSValid = (pData[4] & 0x80) != 0;
	Info.PTS = (static_cast<uint64_t>(pData[5] & 0x01) << 32) | Load32(&pData[6]);
	Info.LanguageCode = (ExtensionLength >= 3) ? Load24(&pData[15]) : 0;
	Info.Resolution = (ExtensionLength >= 4) ? pData[18] : 1;

	if (m_pCaptionHandler != nullptr)
		m_pCaptionHandler->OnTTMLCaption(this, Info, pData + HeaderSize, DataSize - HeaderSize);
}


int CaptionFilter::GetServiceIndexByID(uint16_t ServiceID) const
{
	for (size_t i = 0; i < m_ServiceList.size(); i++) {
		if (m_ServiceList[i].ServiceID == ServiceID)
			return static_cast<int>(i);
	}
	return -1;
}


CaptionParser * CaptionFilter::GetCurrentCaptionParser() const
{
	if (m_TargetESPID != PID_INVALID) {
		CaptionStream *pStream = m_PIDMapManager.GetMapTarget<CaptionStream>(m_TargetESPID);

		if (pStream != nullptr)
			return pStream->GetParser();
	}

	return nullptr;
}


void CaptionFilter::OnPATSection(const PSITableBase *pTable, const PSISection *pSection)
{
	const PATTable *pPATTable = dynamic_cast<const PATTable *>(pTable);
	if (LIBISDB_TRACE_ERROR_IF(pPATTable == nullptr))
		return;

	// 現PMTのPIDをアンマップする
	for (size_t i = 0; i < m_ServiceList.size(); i++) {
		m_PIDMapManager.UnmapTarget(m_ServiceList[i].PMTPID);
		for (size_t j = 0; j < m_ServiceList[i].CaptionESList.size(); j++)
			m_PIDMapManager.UnmapTarget(m_ServiceList[i].CaptionESList[j].PID);
		if (m_ServiceList[i].TTMLESPID != PID_INVALID)
			m_PIDMapManager.UnmapTarget(m_ServiceList[i].TTMLESPID);
	}

	m_TargetESPID = PID_INVALID;
	m_TargetTTMLESPID = PID_INVALID;

	m_ServiceList.resize(pPATTable->GetProgramCount());

	for (size_t i = 0; i < m_ServiceList.size(); i++) {
		const uint16_t PMTPID = pPATTable->GetPMTPID(static_cast<uint16_t>(i));

		m_ServiceList[i].ServiceID = pPATTable->GetProgramNumber(static_cast<uint16_t>(i));
		m_ServiceList[i].PMTPID = PMTPID;
		m_ServiceList[i].CaptionESList.clear();
		m_ServiceList[i].TTMLESPID = PID_INVALID;

		m_PIDMapManager.MapTarget(PMTPID, PSITableBase::CreateWithHandler<PMTTable>(&CaptionFilter::OnPMTSection, this));
	}
}


void CaptionFilter::OnPMTSection(const PSITableBase *pTable, const PSISection *pSection)
{
	const PMTTable *pPMTTable = dynamic_cast<const PMTTable *>(pTable);
	if (LIBISDB_TRACE_ERROR_IF(pPMTTable == nullptr))
		return;

	const int ServiceIndex = GetServiceIndexByID(pPMTTable->GetProgramNumberID());
	if (ServiceIndex < 0)
		return;

	ServiceInfo &Info = m_ServiceList[ServiceIndex];

	Info.CaptionESList.clear();

	uint16_t TTMLESPID = PID_INVALID;

	for (int ESIndex = 0; ESIndex < pPMTTable->GetESCount(); ESIndex++) {
		const uint8_t StreamType = pPMTTable->GetStreamType(ESIndex);

		if (StreamType == STREAM_TYPE_CAPTION) {
			CaptionESInfo CaptionInfo;

			CaptionInfo.PID = pPMTTable->GetESPID(ESIndex);
			CaptionInfo.ComponentTag = 0xFF;

			const DescriptorBlock *pDescBlock = pPMTTable->GetItemDescriptorBlock(ESIndex);
			if (pDescBlock != nullptr) {
				const StreamIDDescriptor *pStreamIDDesc = pDescBlock->GetDescriptor<StreamIDDescriptor>();

				if (pStreamIDDesc != nullptr)
					CaptionInfo.ComponentTag = pStreamIDDesc->GetComponentTag();
			}

			Info.CaptionESList.push_back(CaptionInfo);

			CaptionStream *pStream = new CaptionStream(Is1SegPMTPID(Info.PMTPID));
			m_PIDMapManager.MapTarget(CaptionInfo.PID, pStream);
		} else if (StreamType == STREAM_TYPE_PRIVATE_SECTIONS && TTMLESPID == PID_INVALID) {
			const DescriptorBlock *pDescBlock = pPMTTable->GetItemDescriptorBlock(ESIndex);
			if (pDescBlock != nullptr) {
				const RegistrationDescriptor *pRegDesc = pDescBlock->GetDescriptor<RegistrationDescriptor>();

				if (pRegDesc != nullptr && pRegDesc->GetFormatIdentifier() == FORMAT_IDENTIFIER_D4KA)
					TTMLESPID = pPMTTable->GetESPID(ESIndex);
			}
		}
	}

	if (TTMLESPID != Info.TTMLESPID) {
		if (Info.TTMLESPID != PID_INVALID) {
			if (m_TargetTTMLESPID == Info.TTMLESPID)
				m_TargetTTMLESPID = PID_INVALID;
			m_PIDMapManager.UnmapTarget(Info.TTMLESPID);
		}
		Info.TTMLESPID = TTMLESPID;
		if (TTMLESPID != PID_INVALID)
			m_PIDMapManager.MapTarget(TTMLESPID, new TTMLCaptionStream);
	}

	SetTargetStream(m_TargetServiceID, m_TargetComponentTag);
}


} // namespace LibISDB
