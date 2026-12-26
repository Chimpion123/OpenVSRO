-- Reconstructed best-match from OpenVSRO SR_ShardManager/AQStatementJobs.cpp:136
-- and live SRO_VT_SHARD.{_RentItemInfo, _Items, _RefObjCommon} schemas.
-- NOTE: Original Joymax report column layout and @byType modes are not in OpenVSRO or vSRO 1.188.
-- Compatible with SQL Server 2008+.
USE [SRO_VT_SHARD]
GO

IF OBJECT_ID(N'[dbo].[_Query_Statistics_RentItem]', N'P') IS NOT NULL
    DROP PROCEDURE [dbo].[_Query_Statistics_RentItem];
GO

CREATE PROCEDURE [dbo].[_Query_Statistics_RentItem]
    @szDate VARCHAR(64),
    @byType TINYINT
AS
BEGIN
    SET NOCOUNT ON;

    DECLARE @dtTarget DATETIME;
    SET @dtTarget = CASE WHEN ISDATE(@szDate) = 1 THEN CONVERT(DATETIME, @szDate) ELSE NULL END;

    SELECT
        r.[nRentType],
        c.[CodeName128],
        COUNT(*) AS [ItemCount],
        MIN(r.[PeriodBeginTime]) AS [FirstBeginTime],
        MAX(r.[PeriodEndTime]) AS [LastEndTime]
    FROM [dbo].[_RentItemInfo] AS r WITH (NOLOCK)
    INNER JOIN [dbo].[_Items] AS i WITH (NOLOCK)
        ON i.[ID64] = r.[nItemDBID]
    INNER JOIN [dbo].[_RefObjCommon] AS c WITH (NOLOCK)
        ON c.[ID] = i.[RefItemID]
    WHERE
        (
            @dtTarget IS NULL
            OR (r.[PeriodBeginTime] <= DATEADD(DAY, 1, @dtTarget) AND r.[PeriodEndTime] >= @dtTarget)
        )
        AND (@byType = 0 OR r.[nRentType] = @byType)
    GROUP BY r.[nRentType], c.[CodeName128]
    ORDER BY r.[nRentType], [ItemCount] DESC;
END
GO
