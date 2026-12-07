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
 @file   CaptionFilter.hpp
 @brief  字幕フィルタ
 @author DBCTRADO
*/


#ifndef LIBISDB_CAPTION_FILTER_H
#define LIBISDB_CAPTION_FILTER_H


#include "FilterBase.hpp"
#include "../TS/CaptionParser.hpp"
#include "../TS/PIDMap.hpp"
#include "../TS/PSITable.hpp"
#include <vector>


namespace LibISDB
{

	/** 字幕フィルタクラス */
	class CaptionFilter
		: public SingleIOFilter
		, protected CaptionParser::CaptionHandler
	{
	public:
		/** TTML 字幕の情報 (dantto4k が D4KA の ES に載せる table_id 0xC1) */
		struct TTMLCaptionInfo {
			uint8_t ComponentTag;  /**< 0x30-0x37 字幕、0x38-0x3F 文字スーパー */
			uint8_t DataType;      /**< 0: ARIB-TTML 文書、それ以外はリソース */
			uint8_t TMD;           /**< 追加字幕情報の TMD (下位4ビット) */
			bool PTSValid;         /**< PTS が有効か */
			uint64_t PTS;          /**< 文書の時刻0を提示する PTS */
			uint32_t LanguageCode; /**< ISO 639 言語コード (不明な場合は0) */
			uint8_t Resolution;    /**< 0: 1920x1080、1: 3840x2160 */
		};

		class Handler
		{
		public:
			virtual ~Handler() = default;

			virtual void OnLanguageUpdate(CaptionFilter *pFilter, CaptionParser *pParser) {}
			virtual void OnCaption(
				CaptionFilter *pFilter, CaptionParser *pParser,
				uint8_t Language, const CharType *pText,
				const ARIBStringDecoder::FormatList *pFormatList) {}
			virtual void OnTTMLCaption(
				CaptionFilter *pFilter, const TTMLCaptionInfo &Info,
				const uint8_t *pData, size_t DataSize) {}
		};

		typedef CaptionParser::DRCSMap DRCSMap;

		CaptionFilter();

	// ObjectBase
		const CharType * GetObjectName() const noexcept override { return LIBISDB_STR("CaptionFilter"); }

	// FilterBase
		void Reset() override;
		void SetActiveServiceID(uint16_t ServiceID) override;

	// SingleIOFilter
		bool ProcessData(DataStream *pData) override;

	// CaptionFilter
		bool SetTargetStream(uint16_t ServiceID, uint8_t ComponentTag = 0xFF);
		uint16_t GetTargetServiceID() const noexcept { return m_TargetServiceID; }
		uint8_t GetTargetComponentTag() const noexcept { return m_TargetComponentTag; }
		void SetFollowActiveService(bool Follow);
		bool GetFollowActiveService() const noexcept { return m_FollowActiveService; }
		void SetCaptionHandler(Handler *pHandler);
		Handler * GetCaptionHandler() const { return m_pCaptionHandler; }
		void SetDRCSMap(DRCSMap *pDRCSMap);
		DRCSMap * GetDRCSMap() const { return m_pDRCSMap; }
		int GetLanguageCount() const;
		uint32_t GetLanguageCode(uint8_t LanguageTag) const;
		bool HasTTMLCaptionStream() const;

	protected:
	// CaptionParser::CaptionHandler
		void OnLanguageUpdate(CaptionParser *pParser) override;
		void OnCaption(
			CaptionParser *pParser, uint8_t Language, const CharType *pText,
			const ARIBStringDecoder::FormatList *pFormatList) override;

		int GetServiceIndexByID(uint16_t ServiceID) const;
		CaptionParser * GetCurrentCaptionParser() const;
		void OnPATSection(const PSITableBase *pTable, const PSISection *pSection);
		void OnPMTSection(const PSITableBase *pTable, const PSISection *pSection);
		void OnTTMLCaptionData(const uint8_t *pData, size_t DataSize);

		struct CaptionESInfo {
			uint16_t PID;
			uint8_t ComponentTag;
		};

		struct ServiceInfo {
			uint16_t ServiceID;
			uint16_t PMTPID;
			std::vector<CaptionESInfo> CaptionESList;
			uint16_t TTMLESPID;
		};

		PIDMapManager m_PIDMapManager;

		std::vector<ServiceInfo> m_ServiceList;

		bool m_FollowActiveService;
		uint16_t m_TargetServiceID;
		uint8_t m_TargetComponentTag;
		uint16_t m_TargetESPID;
		uint16_t m_TargetTTMLESPID;
		Handler *m_pCaptionHandler;
		DRCSMap *m_pDRCSMap;
	};

} // namespace LibISDB


#endif // ifndef LIBISDB_CAPTION_FILTER_H
